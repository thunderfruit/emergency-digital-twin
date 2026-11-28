#pragma once
#include <string>
#include "simulation/Simulation.h"

// Writes <base>_agents.csv and <base>_events.csv inside `directory` and returns <base>.
// The name carries scenario, agents, seed and simulated seconds. Throws if it cannot write.
std::string writeReport(const Simulation& simulation, const std::string& directory);
