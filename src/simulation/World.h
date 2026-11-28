#pragma once
#include <memory>
#include <random>
#include <string>
#include <vector>
#include <glm/glm.hpp>

#include "navigation/IPathPlanner.h"
#include "navigation/NavGraph.h"
#include "physics/Collision.h"
#include "scene/Light.h"
#include "simulation/IAgentState.h"

struct Agent {
    std::string name;
    glm::vec3 position{0.0f};  // metres
    glm::vec3 velocity{0.0f};  // metres per second
    std::unique_ptr<IAgentState> state;
    bool evacuated = false;
    float heading = 0.0f;       // radians, 0 faces +Z, pi/2 faces +X
    glm::vec2 drive{0.0f};      // manual control: x steers (1 = one way), y walks forward (-1 back)

    float walkSpeed = 1.2f;
    bool reducedMobility = false;
    bool assisted = false;
    bool warner = false;
    float reaction = 0.0f;  // seconds before reacting to the alarm
    int helping = -1;       // index of the agent being assisted

    int node = 0;           // last waypoint reached
    std::vector<int> path;  // waypoints still to visit, from path[next]
    size_t next = 0;
    int graphVersion = -1;  // graph the path was planned on
    float bestDistance = 1e9f;
    float stuckSeconds = 0.0f;

    // Metrics
    std::string startRoom;
    float distance = 0.0f;
    double evacuationTime = -1.0;
    double congestedSeconds = 0.0;
    double smokeSeconds = 0.0;
    std::vector<int> visited;  // waypoints reached, in order
    int collisions = 0;
};

struct Smoke {
    glm::vec3 centre;
    float radius;
};

// Everything the simulation owns. No OpenGL here.
struct World {
    std::vector<Agent> agents;
    NavGraph graph;
    std::vector<Light> lights;
    std::vector<int> roomNodes;
    std::vector<int> exits;
    glm::vec3 cartSpot{0.0f};
    const IPathPlanner* planner = nullptr;

    bool riskAware = false;
    bool running = false;
    bool alarm = false;
    bool shaking = false;
    double time = 0.0;
    int graphVersion = 0;         // bumped when an edge is blocked or freed
    std::vector<Smoke> smoke;
    std::vector<Box2> obstacles;  // moving or fallen, on top of the walls
    std::vector<std::pair<double, std::string>> events;
    std::mt19937 random;

    // mt19937 output is fixed by the standard; the std distributions are not.
    float uniform() { return static_cast<float>(random()) / static_cast<float>(std::mt19937::max()); }
    void log(const std::string& text) { events.push_back({time, text}); }
    void setBlocked(int edge, bool blocked) {
        if (edge < 0 || edge >= static_cast<int>(graph.edges.size()) || graph.edges[edge].blocked == blocked) return;
        graph.edges[edge].blocked = blocked;
        ++graphVersion;
        log((blocked ? "paso bloqueado " : "paso liberado ") + std::to_string(edge));
    }
};
