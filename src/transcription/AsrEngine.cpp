#include <algorithm>
#include <chrono>
#include <sherpa-onnx/c-api/cxx-api.h>
#include "AsrEngine.h"

using namespace sherpa_onnx::cxx;

namespace {

std::string trimmed(const std::string &s)
{
    const auto begin = s.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return { };
    }
    const auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(begin, end - begin + 1);
}

void emitPartial(const AsrEngine::Callbacks &callbacks, const std::string &text)
{
    if (callbacks.partial) {
        callbacks.partial(text);
    }
}

void emitFinal(const AsrEngine::Callbacks &callbacks, const std::string &text, double start,
               double end)
{
    if (callbacks.final && !text.empty()) {
        callbacks.final(text, start, end);
    }
}

// Streaming model: the recognizer sees every sample, its endpoint detector decides where an
// utterance ends.
class OnlineEngine final : public AsrEngine
{
public:
    OnlineEngine(OnlineRecognizer recognizer, Callbacks callbacks)
        : m_recognizer(std::move(recognizer)),
          m_stream(m_recognizer.CreateStream()),
          m_callbacks(std::move(callbacks))
    {
    }

    void accept(const float *samples, int count) override
    {
        m_stream.AcceptWaveform(SampleRate, samples, count);
        m_samples += count;
        decode(false);
    }

    void flush() override
    {
        // The encoder needs some right context to emit the last tokens
        const std::vector<float> tail(SampleRate * 2 / 5, 0.0f);
        m_stream.AcceptWaveform(SampleRate, tail.data(), static_cast<int32_t>(tail.size()));
        m_stream.InputFinished();
        decode(true);

        m_stream = m_recognizer.CreateStream();
        m_samples += static_cast<int64_t>(tail.size());
        m_utteranceStart = m_samples;
    }

private:
    void decode(bool isLast)
    {
        while (m_recognizer.IsReady(&m_stream)) {
            m_recognizer.Decode(&m_stream);
        }

        const std::string text = trimmed(m_recognizer.GetResult(&m_stream).text);

        if (isLast || m_recognizer.IsEndpoint(&m_stream)) {
            emitFinal(m_callbacks, text, seconds(m_utteranceStart), seconds(m_samples));
            if (!isLast) {
                m_recognizer.Reset(&m_stream);
            }
            m_utteranceStart = m_samples;
            m_lastPartial.clear();
            emitPartial(m_callbacks, { });
        } else if (text != m_lastPartial) {
            m_lastPartial = text;
            emitPartial(m_callbacks, text);
        }
    }

    static double seconds(int64_t samples) { return static_cast<double>(samples) / SampleRate; }

    OnlineRecognizer m_recognizer;
    OnlineStream m_stream;
    Callbacks m_callbacks;
    int64_t m_samples = 0;
    int64_t m_utteranceStart = 0;
    std::string m_lastPartial;
};

// Non-streaming model: Silero VAD cuts the stream into utterances, each one is decoded once it is
// complete. For a live preview the utterance in progress can be re-decoded from its beginning
// every few hundred ms ("simulated streaming"). The interval adapts to the decode time, so the
// previews never take more than about half of the CPU budget.
class VadOfflineEngine final : public AsrEngine
{
public:
    VadOfflineEngine(OfflineRecognizer recognizer, VoiceActivityDetector vad, const ModelSpec &spec,
                     Callbacks callbacks)
        : m_recognizer(std::move(recognizer)),
          m_vad(std::move(vad)),
          m_callbacks(std::move(callbacks)),
          m_partials(spec.partials),
          m_minInterval(static_cast<int64_t>(spec.partialInterval * SampleRate))
    {
    }

    void accept(const float *samples, int count) override
    {
        m_vad.AcceptWaveform(samples, count);
        m_fed += count;

        m_utterance.insert(m_utterance.end(), samples, samples + count);
        drain();

        if (!m_isSpeaking) {
            // Keep a little pre-roll, the VAD fires a bit late
            if (m_utterance.size() > PreRoll) {
                m_utterance.erase(m_utterance.begin(), m_utterance.end() - PreRoll);
            }
            return;
        }

        if (m_partials && m_fed - m_lastPreview >= m_interval && m_utterance.size() >= PreRoll) {
            const auto t0 = std::chrono::steady_clock::now();
            const std::string text =
                    decode(m_utterance.data(), static_cast<int32_t>(m_utterance.size()));
            const std::chrono::duration<double> spent = std::chrono::steady_clock::now() - t0;

            m_interval =
                    std::max(m_minInterval, static_cast<int64_t>(2.0 * spent.count() * SampleRate));
            m_lastPreview = m_fed;
            emitPartial(m_callbacks, text);
        }
    }

    void flush() override
    {
        m_vad.Flush();
        drain();

        // Reset() restarts the VAD's sample counter, keep ours continuous
        m_vad.Reset();
        m_base = m_fed;
        m_isSpeaking = false;
        m_utterance.clear();
        emitPartial(m_callbacks, { });
    }

private:
    static constexpr size_t PreRoll = SampleRate / 2;

    void drain()
    {
        while (!m_vad.IsEmpty()) {
            const SpeechSegment segment = m_vad.Front();
            m_vad.Pop();

            const double start = static_cast<double>(m_base + segment.start) / SampleRate;
            const double end = start + static_cast<double>(segment.samples.size()) / SampleRate;
            emitFinal(m_callbacks,
                      decode(segment.samples.data(), static_cast<int32_t>(segment.samples.size())),
                      start, end);

            // Everything up to here belongs to the finished segment
            m_utterance.clear();
            m_isSpeaking = false;
            emitPartial(m_callbacks, { });
        }

        const bool isDetected = m_vad.IsDetected();
        if (isDetected && !m_isSpeaking) {
            m_isSpeaking = true;
            m_lastPreview = m_fed;
            m_interval = m_minInterval;
        } else if (!isDetected && m_isSpeaking) {
            // Too short to count as speech, the VAD dropped it
            m_isSpeaking = false;
            emitPartial(m_callbacks, { });
        }
    }

    std::string decode(const float *samples, int32_t count)
    {
        OfflineStream stream = m_recognizer.CreateStream();
        stream.AcceptWaveform(SampleRate, samples, count);
        m_recognizer.Decode(&stream);
        return trimmed(m_recognizer.GetResult(&stream).text);
    }

    OfflineRecognizer m_recognizer;
    VoiceActivityDetector m_vad;
    Callbacks m_callbacks;
    const bool m_partials;
    const int64_t m_minInterval;
    int64_t m_interval = 0;
    int64_t m_fed = 0;
    int64_t m_base = 0;
    int64_t m_lastPreview = 0;
    bool m_isSpeaking = false;
    std::vector<float> m_utterance;
};

std::unique_ptr<AsrEngine> createOnline(const ModelSpec &spec, AsrEngine::Callbacks callbacks,
                                        std::string *error)
{
    OnlineRecognizerConfig config;
    config.feat_config.sample_rate = AsrEngine::SampleRate;

    auto &model = config.model_config;
    model.tokens = spec.tokens;
    model.num_threads = spec.threads;
    model.provider = spec.provider;

    if (spec.family == "transducer") {
        model.transducer.encoder = spec.encoder;
        model.transducer.decoder = spec.decoder;
        model.transducer.joiner = spec.joiner;
    } else if (spec.family == "zipformer2_ctc") {
        model.zipformer2_ctc.model = spec.model;
    } else if (spec.family == "nemo_ctc") {
        model.nemo_ctc.model = spec.model;
    } else {
        *error = "streaming is not supported for " + spec.family;
        return { };
    }

    config.decoding_method = "greedy_search";
    config.enable_endpoint = true;
    config.rule1_min_trailing_silence = 2.4f; // Nothing recognized yet
    config.rule2_min_trailing_silence = spec.endpointSilence;
    config.rule3_min_utterance_length = 20.0f;

    OnlineRecognizer recognizer = OnlineRecognizer::Create(config);
    if (!recognizer.Get()) {
        *error = "sherpa-onnx failed to create the streaming recognizer (details on stderr)";
        return { };
    }

    return std::make_unique<OnlineEngine>(std::move(recognizer), std::move(callbacks));
}

std::unique_ptr<AsrEngine> createOffline(const ModelSpec &spec, AsrEngine::Callbacks callbacks,
                                         std::string *error)
{
    if (spec.vadModel.empty()) {
        *error = "offline models need a VAD model (silero_vad.onnx)";
        return { };
    }

    OfflineRecognizerConfig config;
    config.feat_config.sample_rate = AsrEngine::SampleRate;

    auto &model = config.model_config;
    model.tokens = spec.tokens;
    model.num_threads = spec.threads;
    model.provider = spec.provider;

    if (spec.family == "transducer" || spec.family == "nemo_transducer") {
        model.transducer.encoder = spec.encoder;
        model.transducer.decoder = spec.decoder;
        model.transducer.joiner = spec.joiner;
        if (spec.family == "nemo_transducer") {
            model.model_type = "nemo_transducer";
        }
    } else if (spec.family == "whisper") {
        model.whisper.encoder = spec.encoder;
        model.whisper.decoder = spec.decoder;
        model.whisper.language = spec.language;
    } else if (spec.family == "sense_voice") {
        model.sense_voice.model = spec.model;
        model.sense_voice.language = spec.language.empty() ? "auto" : spec.language;
        model.sense_voice.use_itn = true;
    } else if (spec.family == "nemo_ctc") {
        model.nemo_ctc.model = spec.model;
    } else {
        *error = "offline decoding is not supported for " + spec.family;
        return { };
    }

    config.decoding_method = "greedy_search";

    OfflineRecognizer recognizer = OfflineRecognizer::Create(config);
    if (!recognizer.Get()) {
        *error = "sherpa-onnx failed to create the offline recognizer (details on stderr)";
        return { };
    }

    VadModelConfig vadConfig;
    vadConfig.silero_vad.model = spec.vadModel;
    vadConfig.silero_vad.threshold = 0.5f;
    vadConfig.silero_vad.min_silence_duration = spec.vadMinSilence;
    vadConfig.silero_vad.min_speech_duration = 0.25f;
    vadConfig.silero_vad.max_speech_duration = spec.vadMaxSpeech;
    vadConfig.sample_rate = AsrEngine::SampleRate;
    vadConfig.num_threads = 1;
    vadConfig.provider = "cpu";

    VoiceActivityDetector vad = VoiceActivityDetector::Create(vadConfig, spec.vadMaxSpeech + 30.0f);
    if (!vad.Get()) {
        *error = "sherpa-onnx failed to create the VAD from " + spec.vadModel;
        return { };
    }

    return std::make_unique<VadOfflineEngine>(std::move(recognizer), std::move(vad), spec,
                                              std::move(callbacks));
}

} // namespace

std::unique_ptr<AsrEngine> AsrEngine::create(const ModelSpec &spec, Callbacks callbacks,
                                             std::string *error)
{
    std::string ignored;
    if (!error) {
        error = &ignored;
    }

    if (spec.kind == ModelSpec::Kind::Online) {
        return createOnline(spec, std::move(callbacks), error);
    }
    return createOffline(spec, std::move(callbacks), error);
}
