#pragma once
#include <chrono>
#include <future>
#include <optional>
#include <string>
#include <vector>

#include "ai/Intent.h"
#include "ai/OllamaModel.h"
#include "voice/Audio.h"
#include "voice/ExternalTools.h"
#include "voice/Visemes.h"

// What was heard and understood, waiting to be executed on the main thread.
struct Heard {
    Transcript transcript;
    std::vector<Intent> intents;
    bool keywordsOnly = false;
    double sttMs = 0.0, modelMs = 0.0;
    std::chrono::steady_clock::time_point speechEnd;
};

// Listen -> transcribe and interpret (worker thread) -> hand back -> speak the answer.
// The simulation is never touched from another thread.
class VoiceSession {
public:
    explicit VoiceSession(const std::string& external);
    bool available() const { return paths_.ready(); }

    // Start listening; pressed again it cancels listening, thinking or speaking.
    void talk(const std::string& scene);
    // Call every frame. Returns an order once it has been understood.
    std::optional<Heard> update();
    void say(const std::string& text);
    void repeat();
    void silence();

    const std::string& status() const { return status_; }
    Viseme mouth() const;

    bool useModel = true;  // Ollama; off: keyword rules
    bool lipSync = true;

private:
    VoicePaths paths_;
    Audio audio_;
    std::string scene_;
    std::string status_;
    std::string lastAnswer_;
    std::string waiting_;  // an answer that arrived while another was being synthesized
    bool listening_ = false;
    bool discard_ = false;
    std::future<Heard> thinking_;
    std::future<Speech> synthesizing_;
    std::vector<VisemeKey> visemes_;
};
