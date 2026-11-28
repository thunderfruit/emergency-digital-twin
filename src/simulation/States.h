#pragma once
#include <memory>
#include "simulation/World.h"

// Each state only decides where to go; the simulation moves the agent.
#define TWIN_STATE(Class, text)                                                  \
    class Class : public IAgentState {                                           \
    public:                                                                      \
        const char* name() const override { return text; }                       \
        std::unique_ptr<IAgentState> update(Agent&, World&, double) override;    \
                                                                                 \
    private:                                                                     \
        double elapsed_ = 0.0;                                                   \
    }

TWIN_STATE(ExploreState, "explorar");
TWIN_STATE(WarnState, "advertir");
TWIN_STATE(EvacuateState, "evacuar");
TWIN_STATE(AssistState, "auxiliar");
TWIN_STATE(WaitState, "esperar");
#undef TWIN_STATE

// Spoken orders. Both ignore the alarm until another order or a restart.
class OrderState : public IAgentState {
public:
    // Goes to a waypoint, or keeps close to another agent when `follow` is not -1.
    explicit OrderState(int goal, int follow = -1) : goal_(goal), follow_(follow) {}
    const char* name() const override { return follow_ < 0 ? "ir" : "seguir"; }
    std::unique_ptr<IAgentState> update(Agent&, World&, double) override;

private:
    int goal_;
    int follow_;
    bool planned_ = false;
};

class HaltState : public IAgentState {
public:
    const char* name() const override { return "detenido"; }
    std::unique_ptr<IAgentState> update(Agent&, World&, double) override;
};

// The keyboard moves the agent through Agent::drive; collisions still apply.
class ManualState : public IAgentState {
public:
    const char* name() const override { return "manual"; }
    std::unique_ptr<IAgentState> update(Agent&, World&, double) override;
};

// Replaces an agent's state, letting go of whoever it was helping.
void giveState(World& world, int agent, std::unique_ptr<IAgentState> state);

// Plans from the last waypoint reached. False if the goal cannot be reached.
bool planPath(Agent& agent, const World& world, int goal);
