#pragma once
#include "navigation/IPathPlanner.h"

// Shortest path over unblocked edges; edge cost is its length in metres.
class DijkstraPlanner : public IPathPlanner {
public:
    std::vector<int> plan(const NavGraph& graph, int start, int goal, int* expanded = nullptr) const override;

protected:
    // Estimate of what is left to the goal. Zero turns the search into Dijkstra.
    virtual float heuristic(const glm::vec3&, const glm::vec3&) const { return 0.0f; }
};

// Straight-line distance never overestimates the walk, so the result stays optimal.
class AStarPlanner : public DijkstraPlanner {
protected:
    float heuristic(const glm::vec3& node, const glm::vec3& goal) const override { return glm::distance(node, goal); }
};
