#pragma once
#include <memory>
#include "simulation/IScenario.h"

enum class ScenarioKind { None, Alarm, Fire, Earthquake, Crowd };

struct Params {
    int agents = 40;
    unsigned seed = 1;
    bool running = false;    // people with full mobility run while evacuating
    bool riskAware = false;  // routes avoid smoke and crowds instead of only blocked passages
    glm::vec3 origin{37.0f, 0.0f, 12.4f};  // where the fire starts
};

// Academic models; their simplifications are listed in docs/SIMULATION.md.
std::unique_ptr<IScenario> makeScenario(ScenarioKind kind, const Params& params);
