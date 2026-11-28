#pragma once
#include <string>
#include <vector>
#include "ai/ILanguageModel.h"

// Small local model served by Ollama. It only picks intents from the closed list; if it cannot be
// reached or answers something unusable, the keyword rules take over.
class OllamaModel : public ILanguageModel {
public:
    explicit OllamaModel(std::string workDirectory, std::string model = "qwen2.5:1.5b")
        : work_(std::move(workDirectory)), model_(std::move(model)) {}
    // What the scene looks like now, sent along with the order.
    void setScene(const std::string& scene) { scene_ = scene; }
    std::vector<Intent> interpret(const std::string& text) override;
    bool usedFallback() const { return fallback_; }

private:
    std::string work_, model_, scene_;
    bool fallback_ = false;
};

// The parts of a sentence, normalized, split at punctuation and " y ".
std::vector<std::string> splitClauses(const std::string& text);
// The model's JSON answer ({"intents": [...]}, one per part) checked. Empty: unusable.
std::vector<Intent> parseIntents(const std::string& json, const std::vector<std::string>& clauses);
