#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <glm/glm.hpp>

#include "metrics/Report.h"
#include "physics/Collision.h"
#include "physics/Picking.h"
#include "simulation/Simulation.h"

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

static const double kStep = 1.0 / 60.0;

static bool insideWall(const Simulation& sim, const glm::vec3& p) {
    for (const auto& box : sim.walls())
        if (p.x > box.min.x && p.x < box.max.x && p.z > box.min.y && p.z < box.max.y) return true;
    return false;
}

// Runs until done or the time limit, checking physical limits at every step.
static void run(Simulation& sim, double limit) {
    std::vector<glm::vec3> before;
    while (!sim.finished() && sim.world().time < limit) {
        before.clear();
        for (const auto& a : sim.world().agents) before.push_back(a.velocity);
        sim.step(kStep);
        for (size_t i = 0; i < sim.world().agents.size(); ++i) {
            const Agent& a = sim.world().agents[i];
            CHECK(!insideWall(sim, a.position));
            CHECK(glm::length(a.velocity) <= 1.5f + 1e-3f);
            CHECK(glm::distance(a.velocity, before[i]) <= 2.5f * static_cast<float>(kStep) + 1e-3f ||
                  glm::length(a.velocity) == 0.0f);
        }
    }
}

static int count(const Simulation& sim, const std::string& state) {
    int n = 0;
    for (const auto& a : sim.world().agents) n += !a.evacuated && a.state->name() == state;
    return n;
}

int main() {
    // A circle overlapping a box is pushed out; the grid finds what a full scan would.
    const std::vector<Box2> boxes = {{{0, 0}, {1, 1}}, {{10, 10}, {11, 11}}};
    const SpatialGrid grid(boxes);
    glm::vec2 p(1.1f, 0.5f);
    resolveCircle(p, 0.25f, grid, {});
    CHECK(std::abs(p.x - 1.25f) < 1e-4f && std::abs(p.y - 0.5f) < 1e-4f);
    CHECK(grid.near({0.5f, 0.5f}, 1.0f) == std::vector<int>{0});
    CHECK(grid.near({5.0f, 5.0f}, 1.0f).empty());

    const Floor3 floor = makeFloor3();
    Simulation sim(floor);
    Params params;
    params.agents = 40;
    params.seed = 7;

    // No emergency: people explore and nobody leaves. Nobody starts on top of anybody.
    sim.start(ScenarioKind::None, params);
    sim.step(kStep);
    CHECK(sim.collisions() == 0);
    for (int i = 0; i < 600; ++i) sim.step(kStep);
    CHECK(count(sim, "explorar") == 40);

    // The free camera starts in the open corridor: nothing right in front of it.
    const Ray ahead{floor.freeStart, {1.0f, 0.0f, 0.0f}, 100.0f};
    const auto wall = pick(floor.objects, unitCube(), ahead);
    CHECK(!wall || wall->distance > 20.0f);

    // Same seed, same run.
    Simulation twin(floor);
    sim.start(ScenarioKind::Crowd, params);
    twin.start(ScenarioKind::Crowd, params);
    for (int i = 0; i < 900; ++i) {
        sim.step(kStep);
        twin.step(kStep);
    }
    for (size_t i = 0; i < sim.world().agents.size(); ++i)
        CHECK(sim.world().agents[i].position == twin.world().agents[i].position);

    // Plain alarm: everybody gets out.
    sim.start(ScenarioKind::Alarm, params);
    run(sim, 300.0);
    if (sim.evacuated() != 40) std::cerr << "alarma: salieron " << sim.evacuated() << '\n';
    CHECK(sim.evacuated() == 40);

    // Crowd with a moving obstacle: slower and congested, but it ends.
    params.agents = 80;
    sim.start(ScenarioKind::Crowd, params);
    CHECK(sim.world().agents.size() == 80);
    run(sim, 600.0);
    if (sim.evacuated() != 80) std::cerr << "congestion: salieron " << sim.evacuated() << '\n';
    CHECK(sim.evacuated() == 80);
    CHECK(sim.congestionSeconds() > 0.0);
    CHECK(sim.collisions() > 0);  // 80 people through one corridor do bump into each other

    // Fire at one stairs: everybody still gets out by the other two.
    params.agents = 40;
    params.origin = floor.graph.nodes[floor.exits[0].node];
    sim.start(ScenarioKind::Fire, params);
    run(sim, 300.0);
    CHECK(sim.evacuated() == 40);

    // Every stairs blocked: people wait inside.
    sim.start(ScenarioKind::Alarm, params);
    for (int i = 0; i < static_cast<int>(sim.world().graph.edges.size()); ++i)
        for (int exit : sim.world().exits)
            if (sim.world().graph.edges[i].from == exit || sim.world().graph.edges[i].to == exit)
                sim.world().setBlocked(i, true);
    run(sim, 60.0);
    CHECK(sim.evacuated() == 0);
    CHECK(count(sim, "esperar") > 0);

    sim.start(ScenarioKind::Fire, params);
    run(sim, 20.0);
    bool emergency = false, main_ = false;
    for (const auto& light : sim.world().lights) {
        if (light.group == Light::Group::Emergency) emergency = emergency || light.enabled;
        if (light.group == Light::Group::Main) main_ = main_ || light.enabled;
    }
    CHECK(emergency && !main_);
    CHECK(!sim.world().smoke.empty() && sim.world().smoke[0].radius > 5.0f);

    // Earthquake blocks passages and records it.
    sim.start(ScenarioKind::Earthquake, params);
    run(sim, 300.0);
    int blocked = 0;
    for (const auto& edge : sim.world().graph.edges) blocked += edge.blocked;
    CHECK(blocked >= 2);
    CHECK(sim.world().events.size() >= 2);

    // Restarting leaves nothing behind.
    sim.start(ScenarioKind::Alarm, params);
    for (const auto& edge : sim.world().graph.edges) CHECK(!edge.blocked);
    CHECK(sim.world().smoke.empty() && sim.world().obstacles.empty());

    // Risk-aware routing: off by default; on, smoke makes the segments it covers expensive.
    params.agents = 40;
    params.origin = floor.centre;
    sim.start(ScenarioKind::Fire, params);
    run(sim, 10.0);
    for (const auto& edge : sim.world().graph.edges) CHECK(edge.risk == 0.0f);
    params.riskAware = true;
    sim.start(ScenarioKind::Fire, params);
    run(sim, 10.0);
    float highest = 0.0f;
    for (const auto& edge : sim.world().graph.edges) highest = std::max(highest, edge.risk);
    CHECK(highest > 1.0f);
    run(sim, 300.0);
    double smoked = 0.0;
    size_t walked = 0;
    for (const auto& agent : sim.world().agents) {
        smoked += agent.smokeSeconds;
        walked += agent.visited.size();
    }
    CHECK(smoked > 0.0 && walked > 40);
    params.riskAware = false;
    sim.start(ScenarioKind::Alarm, params);
    run(sim, 300.0);

    // People may run: everybody still gets out, clearly sooner, and nobody with reduced mobility runs.
    const auto meanOut = [&](bool running, float& fastest, float& slowestReduced) {
        params.running = running;
        sim.start(ScenarioKind::Alarm, params);
        fastest = slowestReduced = 0.0f;
        for (int i = 0; i < 60 * 300 && !sim.finished(); ++i) {
            sim.step(1.0 / 60.0);
            for (const auto& agent : sim.world().agents) {
                const float speed = glm::length(agent.velocity);
                fastest = std::max(fastest, speed);
                if (agent.reducedMobility) slowestReduced = std::max(slowestReduced, speed);
            }
        }
        CHECK(sim.finished());
        double total = 0.0;
        for (const auto& agent : sim.world().agents) total += agent.evacuationTime;
        return total / sim.world().agents.size();
    };
    float fast = 0.0f, reduced = 0.0f;
    const double onFoot = meanOut(false, fast, reduced);
    CHECK(fast <= 1.5f + 1e-3f);
    const double ran = meanOut(true, fast, reduced);
    CHECK(fast > 2.2f && reduced <= 1.5f + 1e-3f && ran < 0.85 * onFoot);
    params.running = false;

    // Emergencies pile up: adding one keeps the people, the clock and the first one.
    sim.start(ScenarioKind::Alarm, params);
    run(sim, 5.0);
    const double before = sim.world().time;
    const glm::vec3 where = sim.world().agents[0].position;
    params.origin = floor.centre;
    CHECK(sim.add(ScenarioKind::Fire, params));
    CHECK(sim.world().time == before && sim.world().agents[0].position == where);
    CHECK(sim.active(ScenarioKind::Alarm) && sim.active(ScenarioKind::Fire) && !sim.active(ScenarioKind::Earthquake));
    CHECK(!sim.add(ScenarioKind::Fire, params));  // already burning
    CHECK(std::string(sim.scenarioName()) == "alarma+incendio");
    CHECK(sim.add(ScenarioKind::Earthquake, params) && sim.world().shaking);
    run(sim, 14.0);  // run() takes the clock time to stop at, not a duration
    CHECK(!sim.world().shaking && !sim.world().smoke.empty());  // the quake counts its own 6 s
    int closed = 0;
    for (const auto& edge : sim.world().graph.edges) closed += edge.blocked;
    CHECK(closed >= 3);
    sim.start(ScenarioKind::None, params);
    CHECK(std::string(sim.scenarioName()) == "sin emergencia" && !sim.active(ScenarioKind::Fire));
    sim.start(ScenarioKind::Alarm, params);  // the report below needs people who got out
    run(sim, 300.0);

    // The report has one row per agent plus the header.
    const auto directory = std::filesystem::temp_directory_path() / "twin_report_test";
    std::filesystem::remove_all(directory);
    const std::string base = writeReport(sim, directory.string());
    std::ifstream agents(base + "_agents.csv");
    int rows = 0;
    for (std::string line; std::getline(agents, line);) ++rows;
    CHECK(rows == 41);
    std::ifstream again(base + "_agents.csv");
    std::string header, first;
    std::getline(again, header);
    std::getline(again, first);
    CHECK(header.find(",smoke_s,exit,route") != std::string::npos);
    CHECK(first.find("la escalera") != std::string::npos && first.find('-') != std::string::npos);
    CHECK(std::filesystem::exists(base + "_events.csv"));
    std::filesystem::remove_all(directory);

    std::cout << "ok\n";
}
