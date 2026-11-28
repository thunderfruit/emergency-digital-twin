#include <cstdlib>
#include <iostream>
#include <glm/glm.hpp>

#include "navigation/Planners.h"
#include "navigation/Route.h"
#include "physics/Picking.h"
#include "scene/Floor3.h"

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

int main() {
    // Square with a shortcut: 0-1-3 is shorter than 0-2-3.
    NavGraph square;
    square.nodes = {{0, 0, 0}, {1, 0, 0}, {0, 0, 3}, {1, 0, 1}};
    square.edges = {{0, 1}, {1, 3}, {0, 2}, {2, 3}};
    const DijkstraPlanner dijkstra;
    const AStarPlanner astar;
    CHECK(dijkstra.plan(square, 0, 3) == (std::vector<int>{0, 1, 3}));
    CHECK(astar.plan(square, 0, 3) == (std::vector<int>{0, 1, 3}));
    CHECK(std::abs(routeLength(square, {0, 1, 3}) - 2.0f) < 1e-4f);
    square.edges[1].blocked = true;
    CHECK(astar.plan(square, 0, 3) == (std::vector<int>{0, 2, 3}));
    square.edges[3].blocked = true;
    CHECK(astar.plan(square, 0, 3).empty());
    CHECK(astar.plan(square, 0, 0) == (std::vector<int>{0}));
    CHECK(astar.plan(square, -1, 3).empty() && astar.plan(square, 0, 99).empty());
    CHECK(nearestEdge(square, {0, 0, 1.5f}) == 2);

    // Risk makes a segment cost more than its length: both planners go around it.
    NavGraph detour;
    detour.nodes = {{0, 0, 0}, {4, 0, 0}, {0, 0, 3}, {4, 0, 3}};
    detour.edges = {{0, 1}, {0, 2}, {2, 3}, {3, 1}};
    CHECK(astar.plan(detour, 0, 1).size() == 2);
    detour.edges[0].risk = 3.0f;  // 4 m now cost 16, the way around 10
    CHECK(astar.plan(detour, 0, 1).size() == 4 && dijkstra.plan(detour, 0, 1).size() == 4);
    CHECK(std::abs(routeCost(detour, {0, 1}) - 16.0f) < 1e-4f);
    CHECK(std::abs(routeLength(detour, {0, 1}) - 4.0f) < 1e-4f);
    CHECK(planToExit(dijkstra, detour, 0, {1, 2}).back() == 2);  // the exit is chosen by cost too
    detour.edges[0].blocked = true;
    CHECK(std::isinf(routeCost(detour, {0, 1})));

    const Floor3 floor = makeFloor3();
    const NavGraph& graph = floor.graph;
    CHECK(floor.rooms.size() == 10);
    CHECK(floor.exits.size() == 3);

    // Size given by the team: corridor of 89 m (the first slab), 3.20 m buildings.
    CHECK(std::abs(floor.objects.front().scale.x - 89.0f) < 1e-3f);
    CHECK(floor.objects.front().scale.z > 4.5f && floor.objects.front().scale.z < 6.0f);
    for (const auto& object : floor.objects)
        if (object.name == "pared")
            CHECK(std::abs(object.scale.y - 3.2f) < 1e-4f || std::abs(object.scale.y - 1.1f) < 1e-4f ||
                  std::abs(object.scale.y - 2.35f) < 1e-4f);  // buildings, parapets, window sills

    // Every room reaches each of the three stairs, both planners agree, and A* does not expand more.
    for (const auto& room : floor.rooms)
        for (const auto& exit : floor.exits) {
            int expandedD = 0, expandedA = 0;
            const auto a = astar.plan(graph, room.node, exit.node, &expandedA);
            const auto d = dijkstra.plan(graph, room.node, exit.node, &expandedD);
            if (a.empty()) std::cerr << "sin ruta: " << room.name << " a " << exit.name << '\n';
            CHECK(!a.empty() && !d.empty());
            CHECK(std::abs(routeLength(graph, a) - routeLength(graph, d)) < 1e-3f);
            CHECK(expandedA <= expandedD);
        }

    // The five classrooms are open: their waypoint is inside, beyond the corridor walls, with desks.
    int inside = 0, desks = 0;
    for (const auto& room : floor.rooms)
        if (room.name.rfind("Aula", 0) == 0)
            inside += std::abs(graph.nodes[room.node].z - floor.freeStart.z) > 4.0f;
    for (const auto& object : floor.objects) desks += object.name == "mesa";
    CHECK(inside == 5);
    CHECK(desks >= 40);

    // Evacuating takes the closest stairs, and another one when that way is cut.
    const std::vector<int> exits = exitNodes(floor);
    const int aula306 = floor.rooms.front().node;
    CHECK(planToExit(astar, graph, aula306, exits).back() == exits[0]);
    NavGraph cut = graph;
    for (auto& edge : cut.edges)
        if (edge.from == exits[0] || edge.to == exits[0]) edge.blocked = true;
    CHECK(planToExit(astar, cut, aula306, exits).back() == exits[1]);
    CHECK(planToExit(astar, graph, aula306, {}).empty());

    // No edge goes through a wall or a piece of furniture (checked at knee height).
    std::vector<SceneObject> obstacles;
    for (const auto& object : floor.objects)
        if (object.name != "piso") obstacles.push_back(object);
    int crossings = 0;
    for (const auto& edge : graph.edges) {
        glm::vec3 a = graph.nodes[edge.from], b = graph.nodes[edge.to];
        a.y = b.y = 0.5f;
        const float length = glm::distance(a, b);
        const auto hit = pick(obstacles, unitCube(), {a, (b - a) / length, length});
        if (hit) {
            std::cerr << "arista " << edge.from << "-" << edge.to << " cruza " << obstacles[hit->object].name
                      << " en " << hit->point.x << ", " << hit->point.z << '\n';
            ++crossings;
        }
    }
    CHECK(crossings == 0);

    // The follower covers exactly the distance asked, and stops at the end.
    const std::vector<glm::vec3> path = {{0, 0, 0}, {2, 0, 0}, {2, 0, 2}};
    size_t next = 1;
    glm::vec3 position = path[0];
    moveAlong(position, path, next, 3.0f);
    CHECK(glm::distance(position, glm::vec3(2, 0, 1)) < 1e-4f && next == 2);
    moveAlong(position, path, next, 100.0f);
    CHECK(glm::distance(position, path.back()) < 1e-4f && next == path.size());

    std::cout << "ok\n";
}
