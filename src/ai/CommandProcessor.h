#pragma once
#include <chrono>
#include <string>
#include <vector>

#include "ai/Commands.h"
#include "ai/KeywordModel.h"

struct Reply {
    std::string intent;
    std::string clause;
    bool ok = false;
    std::string message;
    double milliseconds = 0.0;  // from receiving the text to the action being done
};

// Text in, validated actions on the simulation out. Voice will feed the same entry point.
class CommandProcessor {
public:
    CommandProcessor(Simulation& simulation, const Floor3& floor) : context_{simulation, floor} { registerCommands(registry_); }
    std::vector<Reply> process(const std::string& text);  // keyword rules
    // Executes intents already understood elsewhere (voice). Times are measured from `since`.
    std::vector<Reply> run(const std::vector<Intent>& intents, std::chrono::steady_clock::time_point since);
    int avatar() const { return context_.avatar; }

private:
    KeywordModel keywords_;
    ILanguageModel& model_ = keywords_;  // typed orders: always available, no external service
    CommandRegistry registry_;
    CommandContext context_;
};

// Appends one CSV row per reply: transcript, intent, parameters, result, time.
void appendLog(const std::string& path, const std::string& transcript, const std::vector<Reply>& replies);
