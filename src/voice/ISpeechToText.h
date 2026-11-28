#pragma once
#include <string>

struct Transcript {
    std::string text;
    float confidence = 0.0f;  // 0 to 1
};

// WhisperStt, FakeStt.
class ISpeechToText {
public:
    virtual ~ISpeechToText() = default;
    virtual Transcript transcribe(const std::string& wavPath) = 0;
};
