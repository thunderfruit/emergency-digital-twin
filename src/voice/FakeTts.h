#pragma once
#include "voice/ITextToSpeech.h"

// Offline test mode: no audio, estimated duration so lip sync can still be driven.
class FakeTts : public ITextToSpeech {
public:
    Speech synthesize(const std::string& text) override { return {"", 0.06 * text.size()}; }
};
