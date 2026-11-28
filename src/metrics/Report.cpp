#include "metrics/Report.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

std::string writeReport(const Simulation& simulation, const std::string& directory) {
    std::filesystem::create_directories(directory);
    const World& world = simulation.world();
    std::string scenario = simulation.scenarioName();
    for (char& c : scenario)
        if (c == ' ') c = '_';
    const std::string base = (std::filesystem::path(directory) /
                              (scenario + "_n" + std::to_string(world.agents.size()) + "_seed" +
                               std::to_string(simulation.params().seed) + "_t" +
                               std::to_string(static_cast<int>(world.time))))
                                 .string();

    std::ofstream agents(base + "_agents.csv");
    agents << "agent,start_room,state,reduced_mobility,evacuated,evacuation_s,distance_m,congested_s,collisions,smoke_s,exit,route\n";
    for (const auto& a : world.agents) {
        std::string exit, route;
        for (const auto& room : simulation.floor().exits)
            if (a.evacuated && room.node == a.node) exit = room.name;
        for (int node : a.visited) route += (route.empty() ? "" : "-") + std::to_string(node);
        agents << a.name << ',' << a.startRoom << ',' << (a.evacuated ? "fuera" : a.state->name()) << ','
               << a.reducedMobility << ',' << a.evacuated << ',' << a.evacuationTime << ',' << a.distance << ','
               << a.congestedSeconds << ',' << a.collisions << ',' << a.smokeSeconds << ',' << exit << ',' << route << '\n';
    }

    std::ofstream events(base + "_events.csv");
    events << "time_s,event\n";
    for (const auto& [time, text] : world.events) events << time << ',' << text << '\n';

    if (!agents || !events) throw std::runtime_error("No se pudo escribir " + base);
    return base;
}
