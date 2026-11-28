// Runs one scenario without a window and writes its CSV files.
// Usage: twin_experiment <alarma|incendio|sismo|congestion> <agents> <seed> [directory] [--riesgo] [--correr] [--origen N]
//        --riesgo: risk-aware routing. --origen N: the fire starts at waypoint N.
//        twin_experiment rutas [directory]      A* against Dijkstra from every room
#include <cstdlib>
#include <iostream>
#include <string>

#include <chrono>
#include <fstream>

#include "metrics/Report.h"
#include "navigation/Planners.h"
#include "navigation/Route.h"

namespace {

void comparePlanners(const std::string& directory) {
    const Floor3 floor = makeFloor3();
    const DijkstraPlanner dijkstra;
    const AStarPlanner astar;
    const std::string path = directory + "/planners.csv";
    std::ofstream file(path);
    file << "room,planner,length_m,expanded_nodes,microseconds\n";
    for (const Room& room : floor.rooms) {
        const struct { const char* name; const IPathPlanner& planner; } both[] = {{"dijkstra", dijkstra}, {"astar", astar}};
        for (const auto& [name, planner] : both) {
            int expanded = 0;
            std::vector<int> route;
            const auto start = std::chrono::steady_clock::now();
            for (int i = 0; i < 1000; ++i) route = planToExit(planner, floor.graph, room.node, exitNodes(floor), &expanded);
            const double micro = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count();
            file << room.name << ',' << name << ',' << routeLength(floor.graph, route) << ',' << expanded << ','
                 << micro / 1000 << '\n';
        }
    }
    if (!file) throw std::runtime_error("No se pudo escribir " + path);
    std::cout << path << '\n';
}

}  // namespace

int main(int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    if (name == "rutas") {
        try {
            comparePlanners(argc > 2 ? argv[2] : DATA_DIR);
        } catch (const std::exception& error) {
            std::cerr << error.what() << '\n';
            return 1;
        }
        return 0;
    }
    const ScenarioKind kind = name == "alarma"     ? ScenarioKind::Alarm
                              : name == "incendio" ? ScenarioKind::Fire
                              : name == "sismo"    ? ScenarioKind::Earthquake
                              : name == "congestion" ? ScenarioKind::Crowd
                                                     : ScenarioKind::None;
    if (argc < 4 || kind == ScenarioKind::None) {
        std::cerr << "uso: twin_experiment <alarma|incendio|sismo|congestion> <agentes> <semilla> [carpeta]\n";
        return 1;
    }
    Params params;
    std::string directory = DATA_DIR;
    int origin = -1;
    for (int i = 4; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--riesgo") params.riskAware = true;
        else if (arg == "--correr") params.running = true;
        else if (arg == "--origen" && i + 1 < argc) origin = std::atoi(argv[++i]);
        else directory = arg;
    }
    params.agents = std::atoi(argv[2]);
    params.seed = static_cast<unsigned>(std::strtoul(argv[3], nullptr, 10));
    try {
        const Floor3 floor = makeFloor3();
        Simulation simulation(floor);
        if (origin >= 0) params.origin = floor.graph.nodes.at(static_cast<size_t>(origin));
        simulation.start(kind, params);
        while (!simulation.finished() && simulation.world().time < 300.0) simulation.step(1.0 / 60.0);
        const std::string base = writeReport(simulation, directory);
        std::cout << name << ": " << simulation.evacuated() << '/' << simulation.world().agents.size()
                  << " evacuados en " << simulation.world().time << " s, " << simulation.collisions()
                  << " colisiones\n" << base << "_agents.csv\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
