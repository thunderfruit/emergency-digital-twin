#pragma once
#include <optional>
#include <string>

#include "scene/Floor3.h"
#include "simulation/Simulation.h"
#include "ui/InspectorPanel.h"
#include "ui/OrderPanel.h"

enum class Mode { Simulation, Inspector, Present };

// What was pressed on screen this frame; the application carries it out.
struct HudActions {
    std::optional<Mode> mode;
    std::optional<int> camera;  // 0 to 4
    std::optional<Light::Group> light;
    std::optional<ScenarioKind> start;
    std::optional<std::string> order;
    std::optional<glm::vec3> fireAt, blockAt;  // clicks on the plan
    bool pause = false, exportCsv = false, listen = false, planner = false, startHere = false, block = false;
};

struct HudState {
    Mode mode;
    int camera;
    bool paused;
    const Simulation& simulation;
    const Floor3& floor;
    const RouteState& route;
    const std::string& message;
    const std::string& voice;  // status of the voice session
    int avatar;                // index of the agent that takes orders
    glm::vec3 origin;          // where the next fire starts
};

// Shading, title, cameras, lights, modes and key hints.
void drawFrame(const HudState& state, HudActions& actions);
// Route and scenario on the right; plan, emergencies, count and orders along the bottom.
void drawSimulationMode(const HudState& state, Params& params, OrderBox& orders, HudActions& actions);
// The evacuation sign and the avatar's last reply, for showing to an audience.
void drawPresentation(const HudState& state, const OrderBox& orders);
// Actions floating beside the selected point (logical pixels).
void drawPickActions(glm::vec2 at, const char* label, HudActions& actions);
