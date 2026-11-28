#pragma once
#include <string>
#include "ai/Intent.h"
#include "scene/Floor3.h"
#include "simulation/Simulation.h"

struct CommandResult {
    bool ok = false;
    std::string message;  // built from what the engine really did; this is what the avatar says
};

// What a command may touch.
struct CommandContext {
    Simulation& simulation;
    const Floor3& floor;
    int avatar = 0;           // index of the agent being spoken to
    std::string explanation{};  // why the last route was chosen
};

// One class per intent.
class ICommand {
public:
    virtual ~ICommand() = default;
    virtual std::string intent() const = 0;
    // Check preconditions here and return ok=false instead of guessing.
    virtual CommandResult execute(CommandContext& context, const Intent& intent) = 0;
};
