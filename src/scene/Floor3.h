#pragma once
#include <string>
#include <vector>

#include "navigation/NavGraph.h"
#include "scene/Light.h"
#include "scene/SceneNode.h"
#include "scene/SceneObject.h"

struct Room {
    std::string name;
    int node = 0;  // waypoint in front of its door, or at the top of the stairs
};

// A classroom doorway: lintel plus two leaves, each on its own hinge node.
struct Door {
    SceneNode node;     // as built: open
    size_t object = 0;  // first of its two leaves in Floor3::objects
    int edge = 0;       // the passage through it is this edge and the next one
};

// The two leaves in world coordinates, swung open against the wall or closed across the opening.
std::vector<SceneObject> doorLeaves(const Door& door, bool closed);
inline SceneObject doorLeaf(const Door& door, bool closed) { return doorLeaves(door, closed).front(); }

// Third floor of the classroom pool, main block only; the five classrooms are open. X runs west to east along the corridor,
// Z north to south, Y up. Proportions from the 2018 evacuation plan, scaled to a corridor of 89 m
// (estimated by the team, not measured yet).
struct Floor3 {
    SceneNode root;                    // the building as a tree
    std::vector<SceneObject> objects;  // the same boxes in world coordinates, for drawing and physics
    std::vector<Door> doors;
    std::vector<Light> lights;
    NavGraph graph;
    std::vector<Room> rooms;  // inside the classrooms; in front of the door of the closed offices
    std::vector<Room> exits;  // west, central and east stairs
    glm::vec3 centre{0.0f};
    glm::vec3 freeStart{0.0f};  // eye height, west end of the corridor, facing +X
    glm::vec3 cartSpot{0.0f};   // where the moving obstacle crosses the corridor
};

inline std::vector<int> exitNodes(const Floor3& floor) {
    std::vector<int> nodes;
    for (const auto& exit : floor.exits) nodes.push_back(exit.node);
    return nodes;
}

Floor3 makeFloor3();
