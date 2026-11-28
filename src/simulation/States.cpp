#include "simulation/States.h"

#include <algorithm>

#include "navigation/Route.h"

namespace {

bool follow(Agent& agent, const World& world, std::vector<int> path) {
    const int current = agent.next < agent.path.size() ? agent.path[agent.next] : -1;
    agent.path = std::move(path);
    // Do not walk back to the last waypoint if the new route goes on through the one ahead.
    agent.next = agent.path.size() > 1 && agent.path[1] == current ? 1 : 0;
    agent.graphVersion = world.graphVersion;
    agent.bestDistance = 1e9f;
    agent.stuckSeconds = 0.0f;
    return !agent.path.empty();
}

// To whichever stairs are closest by an open way.
bool planOut(Agent& agent, const World& world) {
    auto route = planToExit(*world.planner, world.graph, agent.node, world.exits);
    if (world.riskAware && !route.empty() && agent.next < agent.path.size() &&
        std::find(world.exits.begin(), world.exits.end(), agent.path.back()) != world.exits.end()) {
        // Risks change all the time: switch only for a clearly cheaper way, or people dither.
        std::vector<int> current = {agent.node};
        current.insert(current.end(), agent.path.begin() + static_cast<long>(agent.next), agent.path.end());
        if (current.size() > 1 && current[1] == current[0]) current.erase(current.begin());
        if (routeCost(world.graph, route) > 0.8f * routeCost(world.graph, current)) {
            agent.graphVersion = world.graphVersion;
            return true;
        }
    }
    return follow(agent, world, std::move(route));
}

}  // namespace

bool planPath(Agent& agent, const World& world, int goal) {
    return follow(agent, world, world.planner->plan(world.graph, agent.node, goal));
}

std::unique_ptr<IAgentState> ExploreState::update(Agent& agent, World& world, double dt) {
    if (world.alarm) {
        elapsed_ += dt;
        if (elapsed_ < agent.reaction) return nullptr;
        if (agent.warner) return std::make_unique<WarnState>();
        agent.graphVersion = -1;
        return std::make_unique<EvacuateState>();
    }
    if (agent.next >= agent.path.size() && !world.roomNodes.empty()) {
        const auto choice = static_cast<size_t>(world.uniform() * (world.roomNodes.size() - 1) + 0.5f);
        planPath(agent, world, world.roomNodes[choice]);
    }
    return nullptr;
}

std::unique_ptr<IAgentState> WarnState::update(Agent& agent, World& world, double dt) {
    agent.path.clear();  // stands still while shouting
    agent.next = 0;
    elapsed_ += dt;
    for (auto& other : world.agents)
        if (glm::distance(other.position, agent.position) < 8.0f) other.reaction = 0.0f;
    if (elapsed_ < 3.0) return nullptr;
    agent.graphVersion = -1;
    return std::make_unique<EvacuateState>();
}

std::unique_ptr<IAgentState> EvacuateState::update(Agent& agent, World& world, double) {
    if (agent.graphVersion != world.graphVersion && !planOut(agent, world))
        return std::make_unique<WaitState>();
    if (!agent.warner || agent.reducedMobility) return nullptr;
    // Warners also stop for someone with reduced mobility who is close and alone.
    for (size_t i = 0; i < world.agents.size(); ++i) {
        Agent& other = world.agents[i];
        if (&other == &agent || other.evacuated || !other.reducedMobility || other.assisted) continue;
        if (glm::distance(other.position, agent.position) < 1.5f) {
            other.assisted = true;
            agent.helping = static_cast<int>(i);
            return std::make_unique<AssistState>();
        }
    }
    return nullptr;
}

std::unique_ptr<IAgentState> AssistState::update(Agent& agent, World& world, double) {
    // Follows the same route at the helped person's pace; leaves if they get out or fall behind.
    const Agent& other = world.agents[agent.helping];
    if (other.evacuated || glm::distance(other.position, agent.position) > 6.0f) {
        world.agents[agent.helping].assisted = false;
        agent.helping = -1;
        agent.graphVersion = -1;
        return std::make_unique<EvacuateState>();
    }
    if (agent.graphVersion != world.graphVersion) planOut(agent, world);
    return nullptr;
}

std::unique_ptr<IAgentState> WaitState::update(Agent& agent, World& world, double) {
    agent.next = agent.path.size();
    if (agent.graphVersion == world.graphVersion) return nullptr;
    if (!planOut(agent, world)) return nullptr;
    return std::make_unique<EvacuateState>();
}

std::unique_ptr<IAgentState> OrderState::update(Agent& agent, World& world, double) {
    if (follow_ >= 0) {
        const Agent& other = world.agents[follow_];
        if (other.evacuated) goal_ = other.node;  // the stairs they left by
        else if (glm::distance(other.position, agent.position) < 2.0f) {
            agent.path.clear();  // close enough: wait
            agent.next = 0;
            planned_ = false;
            return nullptr;
        } else if (goal_ != other.node) {
            goal_ = other.node;
            planned_ = false;
        }
    }
    if (!planned_ || agent.graphVersion != world.graphVersion) {
        planPath(agent, world, goal_);
        planned_ = true;
    }
    return nullptr;
}

std::unique_ptr<IAgentState> ManualState::update(Agent& agent, World&, double dt) {
    agent.path.clear();
    agent.next = 0;
    agent.heading -= agent.drive.x * 2.5f * static_cast<float>(dt);  // positive steers to the right
    return nullptr;
}

std::unique_ptr<IAgentState> HaltState::update(Agent& agent, World&, double) {
    agent.path.clear();
    agent.next = 0;
    return nullptr;
}

void giveState(World& world, int agent, std::unique_ptr<IAgentState> state) {
    Agent& a = world.agents.at(static_cast<size_t>(agent));
    if (a.helping >= 0) {
        world.agents[a.helping].assisted = false;
        a.helping = -1;
    }
    a.graphVersion = -1;
    a.state = std::move(state);
}
