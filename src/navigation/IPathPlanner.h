#pragma once
#include <vector>
#include "navigation/NavGraph.h"

// AStar, Dijkstra.
class IPathPlanner {
public:
    virtual ~IPathPlanner() = default;
    // Node indices from start to goal; empty if there is no route.
    // `expanded`, if given, receives how many nodes were examined (to compare planners).
    virtual std::vector<int> plan(const NavGraph& graph, int start, int goal, int* expanded = nullptr) const = 0;
};
