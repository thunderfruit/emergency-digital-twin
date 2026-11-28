#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "navigation/IPathPlanner.h"
#include "navigation/NavGraph.h"
#include "render/DebugGeometry.h"

// Shortest route to whichever exit is closest; empty if none is reachable. `expanded` adds up.
std::vector<int> planToExit(const IPathPlanner& planner, const NavGraph& graph, int from,
                            const std::vector<int>& exits, int* expanded = nullptr);
float routeLength(const NavGraph& graph, const std::vector<int>& route);  // metres
// Length with each segment's risk added; infinite if a segment is blocked or missing.
float routeCost(const NavGraph& graph, const std::vector<int>& route);
int nearestNode(const NavGraph& graph, const glm::vec3& point);  // -1 if the graph is empty
int nearestEdge(const NavGraph& graph, const glm::vec3& point);  // -1 if there are no edges
// Walks `distance` metres towards path[next], moving on through the following points.
void moveAlong(glm::vec3& position, const std::vector<glm::vec3>& path, size_t& next, float distance);
// The route in green and the blocked edges in red.
std::vector<LineVertex> routeLines(const NavGraph& graph, const std::vector<int>& route);
