#pragma once

#include <functional>
#include <memory>
#include <string>
#include "ModelSpec.h"

// Speech-to-text on a continuous 16 kHz mono float stream. Qt-free on purpose.
//
// Not thread-safe: create, feed and destroy it on one thread. accept() runs the network
// synchronously, the caller decides which thread that is.
class AsrEngine
{
public:
    static constexpr int SampleRate = 16000;

    struct Callbacks
    {
        // Hypothesis for the utterance in progress, an empty text clears it
        std::function<void(const std::string &text)> partial;

        // Finished utterance, times in seconds since the stream started
        std::function<void(const std::string &text, double start, double end)> final;
    };

    virtual ~AsrEngine() = default;

    // Samples in [-1, 1] at SampleRate
    virtual void accept(const float *samples, int count) = 0;

    // End of input: decode and emit what is still buffered, then start over
    virtual void flush() = 0;

    // Builds the recognizer (and the VAD for offline models). Takes from ~0.1 s (small streaming
    // models) to several seconds (Parakeet 0.6B).
    static std::unique_ptr<AsrEngine> create(const ModelSpec &spec, Callbacks callbacks,
                                             std::string *error);
};
