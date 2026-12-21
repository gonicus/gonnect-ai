#pragma once

#include <memory>
#include "AsrEngine.h"
#include "ITranscriber.h"

// ITranscriber on top of sherpa-onnx: Parakeet TDT 0.6B v3 (int8, 25 European languages)
// with Silero VAD, an utterance is decoded once the speaker pauses.
class SherpaTranscriber : public ITranscriber
{
public:
    static std::unique_ptr<ITranscriber> create(ITranscriber::FinalResultCallback onFinalResult,
                                                ITranscriber::PartialResultCallback onPartialResult,
                                                QString *description, QString *error);

    explicit SherpaTranscriber(std::unique_ptr<AsrEngine> engine);

    void accept(const float *samples, int count) override;
    void flush() override;

private:
    std::unique_ptr<AsrEngine> m_engine;
};
