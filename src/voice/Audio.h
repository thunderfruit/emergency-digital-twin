#pragma once
#include <memory>
#include <string>
#include <vector>

#include "voice/TurnDetector.h"

// Microphone and speakers through miniaudio (Linux and Windows).
class Audio {
public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    bool startRecording();  // false if there is no microphone
    TurnDetector::State turn() const;
    // Stops and returns what was recorded, 16 kHz mono.
    std::vector<float> stopRecording();

    bool play(const std::string& wavPath);
    void stopPlaying();
    bool playing() const;
    double playedSeconds() const;

private:
    struct State;
    std::unique_ptr<State> state_;
};
