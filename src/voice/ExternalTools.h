#pragma once
#include <string>
#include "voice/ISpeechToText.h"
#include "voice/ITextToSpeech.h"

// Programs and models that tools/setup_voice.sh leaves under external/.
struct VoicePaths {
    std::string whisper, whisperModel, piper, piperVoice, work;  // work: temporary files

    static VoicePaths under(const std::string& external);
    bool ready() const;
};

// whisper.cpp as a separate process. Empty text: silence, noise or failure.
class WhisperStt : public ISpeechToText {
public:
    explicit WhisperStt(const VoicePaths& paths) : paths_(paths) {}
    Transcript transcribe(const std::string& wavPath) override;

private:
    VoicePaths paths_;
};

// Piper as a separate process. The text goes through a file, never into the command line.
class PiperTts : public ITextToSpeech {
public:
    explicit PiperTts(const VoicePaths& paths) : paths_(paths) {}
    Speech synthesize(const std::string& text) override;

private:
    VoicePaths paths_;
};

// Runs a command built only from our own paths and flags. True if it exits with 0.
bool runTool(const std::string& command);
std::string quotePath(const std::string& path);  // not "quoted": std::quoted would also match
