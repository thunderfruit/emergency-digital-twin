#pragma once
#include <optional>
#include <string>
#include <vector>
#include "ai/CommandProcessor.h"

struct OrderBox {
    char text[256] = "";
    std::vector<std::string> lines;  // conversation, newest last
    bool focus = false;
    bool scroll = false;

    void add(const std::string& said, const std::vector<Reply>& replies);
};

// The transcript, what was understood and what the engine answered, in the given area.
// Returns the order when it is sent; sets `listen` when the talk button is pressed.
std::optional<std::string> drawOrderPanel(OrderBox& box, const std::string& status, float x, float y, float width,
                                          float height, bool& listen);
