#pragma once
#include <vector>
#include <glm/glm.hpp>

struct NavEdge {
    int from = 0;
    int to = 0;
    bool blocked = false;
    float risk = 0.0f;  // extra cost per metre (smoke, crowding); 0: the cost is the length
};

// Waypoints measured on site.
struct NavGraph {
    std::vector<glm::vec3> nodes;
    std::vector<NavEdge> edges;
};
