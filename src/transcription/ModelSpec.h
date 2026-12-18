#pragma once

#include <optional>
#include <string>

// Describes which sherpa-onnx recognizer to build for a model directory as it comes out of the
// sherpa-onnx "asr-models" release tarballs.
struct ModelSpec
{
    enum class Kind {
        Online, // Streaming recognizer, real partial results
        Offline, // VAD cuts utterances, offline recognizer decodes them
    };

    Kind kind = Kind::Online;

    // transducer | nemo_transducer | zipformer2_ctc | nemo_ctc | whisper | sense_voice
    std::string family;

    std::string dir;
    std::string name;
    std::string encoder;
    std::string decoder;
    std::string joiner;
    std::string model;
    std::string tokens;

    // Runtime options, set by the caller
    std::string vadModel; // silero_vad.onnx, required for Kind::Offline
    int threads = 2;
    std::string provider = "cpu";
    std::string language; // Whisper and SenseVoice only, empty means auto
    bool partials = false; // Offline: re-decode the running utterance for previews
    float partialInterval = 0.6f; // Seconds between previews
    float endpointSilence = 0.3f; // Online: trailing silence that ends an utterance
    float vadMinSilence = 0.4f; // Offline: silence that ends an utterance
    float vadMaxSpeech = 15.0f; // Offline: force a cut after this many seconds

    std::string describe() const;
};

// mode is "auto", "online" or "offline" (overrides the guess from the directory name)
std::optional<ModelSpec> detectModel(const std::string &dir, const std::string &mode,
                                     std::string *error);
