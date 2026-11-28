#include "navigation/Route.h"

#include <algorithm>
#include <limits>

std::vector<int> planToExit(const IPathPlanner& planner, const NavGraph& graph, int from,
                            const std::vector<int>& exits, int* expanded) {
    std::vector<int> best;
    if (expanded) *expanded = 0;
    for (int exit : exits) {
        int examined = 0;
        auto path = planner.plan(graph, from, exit, &examined);
        if (expanded) *expanded += examined;
        if (!path.empty() && (best.empty() || routeCost(graph, path) < routeCost(graph, best)))
            best = std::move(path);
    }
    return best;
}

float routeLength(const NavGraph& graph, const std::vector<int>& route) {
    float length = 0.0f;
    for (size_t i = 0; i + 1 < route.size(); ++i)
        length += glm::distance(graph.nodes[route[i]], graph.nodes[route[i + 1]]);
    return length;
}

float routeCost(const NavGraph& graph, const std::vector<int>& route) {
    float total = 0.0f;
    for (size_t i = 0; i + 1 < route.size(); ++i) {
        float cheapest = std::numeric_limits<float>::infinity();
        for (const auto& edge : graph.edges) {
            const bool joins = (edge.from == route[i] && edge.to == route[i + 1]) ||
                               (edge.to == route[i] && edge.from == route[i + 1]);
            if (joins && !edge.blocked)
                cheapest = std::min(cheapest, glm::distance(graph.nodes[edge.from], graph.nodes[edge.to]) * (1.0f + edge.risk));
        }
        total += cheapest;
    }
    return total;
}

// Distances ignore height: picked points can be on a wall or a table.
int nearestNode(const NavGraph& graph, const glm::vec3& point) {
    int best = -1;
    float bestDistance = std::numeric_limits<float>::infinity();
    for (size_t i = 0; i < graph.nodes.size(); ++i) {
        const float d = glm::distance(glm::vec2(graph.nodes[i].x, graph.nodes[i].z), glm::vec2(point.x, point.z));
        if (d < bestDistance) {
            bestDistance = d;
            best = static_cast<int>(i);
        }
    }
    return best;
}

int nearestEdge(const NavGraph& graph, const glm::vec3& point) {
    int best = -1;
    float bestDistance = std::numeric_limits<float>::infinity();
    const glm::vec2 p(point.x, point.z);
    for (size_t i = 0; i < graph.edges.size(); ++i) {
        const glm::vec3 a3 = graph.nodes[graph.edges[i].from], b3 = graph.nodes[graph.edges[i].to];
        const glm::vec2 a(a3.x, a3.z), segment = glm::vec2(b3.x, b3.z) - a;
        const float length2 = glm::dot(segment, segment);
        const float t = length2 > 0.0f ? std::clamp(glm::dot(p - a, segment) / length2, 0.0f, 1.0f) : 0.0f;
        const float d = glm::distance(p, a + t * segment);
        if (d < bestDistance) {
            bestDistance = d;
            best = static_cast<int>(i);
        }
    }
    return best;
}

void moveAlong(glm::vec3& position, const std::vector<glm::vec3>& path, size_t& next, float distance) {
    while (next < path.size()) {
        const float left = glm::distance(position, path[next]);
        if (distance < left) {
            position += (path[next] - position) * (distance / left);
            return;
        }
        position = path[next++];
        distance -= left;
    }
}

std::vector<LineVertex> routeLines(const NavGraph& graph, const std::vector<int>& route) {
    std::vector<LineVertex> lines;
    const glm::vec3 up(0.0f, 0.06f, 0.0f);  // just above the floor
    const auto add = [&](int a, int b, const glm::vec3& color) {
        // Three parallel lines: core profile only guarantees 1 pixel wide.
        for (float offset : {-0.04f, 0.0f, 0.04f}) {
            const glm::vec3 shift = up + glm::vec3(offset, 0.0f, offset);
            lines.push_back({graph.nodes[a] + shift, color});
            lines.push_back({graph.nodes[b] + shift, color});
        }
    };
    for (size_t i = 0; i + 1 < route.size(); ++i) add(route[i], route[i + 1], {0.1f, 1.0f, 0.3f});
    for (const auto& edge : graph.edges)
        if (edge.blocked) add(edge.from, edge.to, {1.0f, 0.15f, 0.15f});
    return lines;
}
