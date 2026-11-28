#pragma once
#include <string>
#include <vector>
#include "ai/Intent.h"

class ILanguageModel {
public:
    virtual ~ILanguageModel() = default;
    // Intents in the order they were said. Text only: the model never runs anything.
    virtual std::vector<Intent> interpret(const std::string& text) = 0;
};
