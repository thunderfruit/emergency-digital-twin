#pragma once
#include "ai/ILanguageModel.h"

// Lowercase, accents removed, clause separators (punctuation and " y ") turned into '|'.
std::string normalizeOrder(const std::string& text);

// Offline interpreter for Spanish orders.
class KeywordModel : public ILanguageModel {
public:
    std::vector<Intent> interpret(const std::string& text) override;
};
