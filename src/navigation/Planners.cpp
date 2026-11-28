#include "navigation/Planners.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

std::vector<int> DijkstraPlanner::plan(const NavGraph& graph, int start, int goal, int* expanded) const {
    if (expanded) *expanded = 0;
    const int count = static_cast<int>(graph.nodes.size());
    if (start < 0 || goal < 0 || start >= count || goal >= count) return {};

    std::vector<std::vector<std::pair<int, float>>> neighbours(count);
    for (const auto& edge : graph.edges) {
        if (edge.blocked) continue;
        // Never below the length, so the straight-line heuristic of A* stays admissible.
        const float cost = glm::distance(graph.nodes[edge.from], graph.nodes[edge.to]) * (1.0f + edge.risk);
        neighbours[edge.from].push_back({edge.to, cost});
        neighbours[edge.to].push_back({edge.from, cost});
    }

    std::vector<float> cost(count, std::numeric_limits<float>::infinity());
    std::vector<int> previous(count, -1);
    std::vector<bool> closed(count, false);
    using Entry = std::pair<float, int>;  // (cost so far + heuristic, node)
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
    cost[start] = 0.0f;
    open.push({heuristic(graph.nodes[start], graph.nodes[goal]), start});

    while (!open.empty()) {
        const int node = open.top().second;
        open.pop();
        if (closed[node]) continue;
        closed[node] = true;
        if (expanded) ++*expanded;
        if (node == goal) {
            std::vector<int> path;
            for (int n = goal; n != -1; n = previous[n]) path.push_back(n);
            std::reverse(path.begin(), path.end());
            return path;
        }
        for (const auto& [next, step] : neighbours[node]) {
            if (closed[next] || cost[node] + step >= cost[next]) continue;
            cost[next] = cost[node] + step;
            previous[next] = node;
            open.push({cost[next] + heuristic(graph.nodes[next], graph.nodes[goal]), next});
        }
    }
    return {};
}
