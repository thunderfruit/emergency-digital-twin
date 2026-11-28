#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "navigation/Planners.h"
#include "physics/Collision.h"
#include "scene/Floor3.h"
#include "simulation/Scenarios.h"
#include "simulation/World.h"

constexpr float kAgentRadius = 0.25f;

// Owns the world and advances it with a fixed step, independently of rendering.
class Simulation {
public:
    explicit Simulation(const Floor3& floor);
    Simulation(const Simulation&) = delete;
    Simulation& operator=(const Simulation&) = delete;

    void start(ScenarioKind kind, const Params& params);  // resets everything
    // Another emergency on top of what is going on, keeping people and clock. False if it already is.
    bool add(ScenarioKind kind, const Params& params);
    bool active(ScenarioKind kind) const;
    void step(double dt);

    World& world() { return world_; }
    const World& world() const { return world_; }
    const std::vector<Box2>& walls() const { return grid_.boxes(); }
    const char* scenarioName() const { return name_.c_str(); }  // "alarma+incendio"
    const Params& params() const { return params_; }
    const Floor3& floor() const { return floor_; }
    bool emergency() const { return world_.alarm; }
    bool finished() const;  // an emergency in which everybody got out
    int evacuated() const;
    double congestionSeconds() const;
    int collisions() const;

private:
    void move(Agent& agent, float dt);
    void separate();
    void updateRisk();
    double nextRisk_ = 0.0;

    const Floor3& floor_;
    SpatialGrid grid_;
    AStarPlanner planner_;
    World world_;
    Params params_;
    std::vector<std::pair<ScenarioKind, std::unique_ptr<IScenario>>> scenarios_;
    std::string name_;
    std::vector<bool> touching_;  // pairs already in contact, to count each collision once
};
