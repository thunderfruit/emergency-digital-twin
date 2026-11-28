#pragma once
#include <string>

struct Speech {
    std::string wavPath;  // empty when there is no audio
    double seconds = 0.0;
};

// PiperTts, FakeTts.
class ITextToSpeech {
public:
    virtual ~ITextToSpeech() = default;
    virtual Speech synthesize(const std::string& text) = 0;
};
