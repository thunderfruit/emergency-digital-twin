#pragma once
#include "voice/ISpeechToText.h"

// Offline test mode: the "path" is the typed order itself.
class FakeStt : public ISpeechToText {
public:
    Transcript transcribe(const std::string& typed) override { return {typed, 1.0f}; }
};
