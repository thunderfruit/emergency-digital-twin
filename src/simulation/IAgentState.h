#pragma once
#include <memory>

struct Agent;
struct World;

// Explore, Warn, Evacuate, Assist, Wait.
class IAgentState {
public:
    virtual ~IAgentState() = default;
    virtual const char* name() const = 0;
    // Returns the next state, or nullptr to stay in this one.
    virtual std::unique_ptr<IAgentState> update(Agent& agent, World& world, double dt) = 0;
};
