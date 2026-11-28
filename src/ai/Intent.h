#pragma once
#include <string>

struct Intent {
    std::string name;    // one of the registered commands, or "unknown"
    std::string clause;  // normalized words it came from; commands read their target here
};
