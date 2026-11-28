#include "simulation/Simulation.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "simulation/States.h"

namespace {

constexpr float kMaxSpeed = 1.5f;      // metres per second
constexpr float kAcceleration = 2.5f;  // metres per second squared
constexpr float kReach = 0.4f;         // a waypoint counts as reached this close
// Running: faster, with more grip and a wider reach so that doors can still be taken.
constexpr float kRunFactor = 2.3f;
constexpr float kMaxRunSpeed = 3.2f;
constexpr float kRunAcceleration = 8.0f;
constexpr float kRunReach = 0.65f;

// Risk-aware routing. Chosen before measuring, not tuned to the results.
constexpr double kRiskPeriod = 2.0;   // seconds between updates
constexpr float kSmokeRisk = 3.0f;    // at the centre of the smoke a metre costs 4
constexpr float kCrowdRisk = 1.0f;    // per person per metre of passage
constexpr float kCrowdReach = 1.5f;   // metres from the passage
constexpr float kRiskChange = 0.5f;   // smaller changes do not make anybody replan

std::vector<Box2> wallBoxes(const Floor3& floor) {
    std::vector<Box2> boxes;
    for (const auto& object : floor.objects) {
        if (object.name != "pared" && object.name != "mesa") continue;
        const glm::vec2 centre(object.position.x, object.position.z), half(object.scale.x / 2, object.scale.z / 2);
        boxes.push_back({centre - half, centre + half});
    }
    return boxes;
}

glm::vec2 flat(const glm::vec3& v) { return {v.x, v.z}; }

float distanceToSegment(const glm::vec2& p, const glm::vec2& a, const glm::vec2& b) {
    const glm::vec2 segment = b - a;
    const float length2 = glm::dot(segment, segment);
    const float t = length2 > 0.0f ? std::clamp(glm::dot(p - a, segment) / length2, 0.0f, 1.0f) : 0.0f;
    return glm::distance(p, a + segment * t);
}

}  // namespace

Simulation::Simulation(const Floor3& floor) : floor_(floor), grid_(wallBoxes(floor)) {
    start(ScenarioKind::None, Params{});
}

void Simulation::start(ScenarioKind kind, const Params& params) {
    params_ = params;
    params_.agents = std::clamp(params.agents, 1, 200);
    world_ = World{};
    world_.graph = floor_.graph;
    world_.lights = floor_.lights;
    world_.exits = exitNodes(floor_);
    world_.riskAware = params_.riskAware;
    nextRisk_ = 0.0;
    world_.cartSpot = floor_.cartSpot;
    world_.planner = &planner_;
    world_.random.seed(params_.seed);
    for (const auto& room : floor_.rooms) world_.roomNodes.push_back(room.node);

    for (int i = 0; i < params_.agents; ++i) {
        const Room& room = floor_.rooms[static_cast<size_t>(i) % floor_.rooms.size()];
        Agent agent;
        agent.name = "agente " + std::to_string(i + 1);
        agent.startRoom = room.name;
        agent.node = room.node;
        agent.visited = {room.node};
        const float dx = world_.uniform() - 0.5f, dz = world_.uniform() - 0.5f;
        glm::vec2 spot = flat(world_.graph.nodes[room.node]) + glm::vec2(dx, dz) * 0.8f;
        resolveCircle(spot, kAgentRadius, grid_, {});
        agent.position = {spot.x, 0.0f, spot.y};
        agent.reducedMobility = i % 10 == 9;  // one in ten
        agent.walkSpeed = agent.reducedMobility ? 0.6f : 1.0f + 0.4f * world_.uniform();
        agent.warner = i % 8 == 1;  // agent 0 is the guide avatar: it takes orders, not warns
        agent.reaction = 1.0f + 4.0f * world_.uniform();
        agent.state = std::make_unique<ExploreState>();
        world_.agents.push_back(std::move(agent));
    }
    // Several share a room: spread them before anything is counted.
    touching_.assign(world_.agents.size() * world_.agents.size(), false);
    for (int pass = 0; pass < 20; ++pass) separate();
    for (auto& agent : world_.agents) agent.collisions = 0;
    scenarios_.clear();
    name_ = "sin emergencia";
    world_.running = params_.running;
    add(kind, params);
}

bool Simulation::active(ScenarioKind kind) const {
    for (const auto& scenario : scenarios_)
        if (scenario.first == kind) return true;
    return false;
}

bool Simulation::add(ScenarioKind kind, const Params& params) {
    if (kind == ScenarioKind::None || active(kind)) return false;
    params_.origin = params.origin;
    auto scenario = makeScenario(kind, params_);
    scenario->start(world_);
    name_ = scenarios_.empty() ? scenario->name() : name_ + "+" + scenario->name();
    scenarios_.push_back({kind, std::move(scenario)});
    return true;
}

void Simulation::step(double dt) {
    world_.time += dt;
    for (const auto& scenario : scenarios_) scenario.second->step(world_, dt);
    if (params_.riskAware && world_.alarm && world_.time >= nextRisk_) {
        updateRisk();
        nextRisk_ = world_.time + kRiskPeriod;
    }
    for (auto& agent : world_.agents) {
        if (agent.evacuated) continue;
        if (auto next = agent.state->update(agent, world_, dt)) agent.state = std::move(next);
        move(agent, static_cast<float>(dt));
    }
    separate();
}

void Simulation::move(Agent& agent, float dt) {
    glm::vec2 position = flat(agent.position);
    glm::vec2 desired(0.0f);
    const std::string doing = agent.state->name();
    // Who runs: those evacuating on their own legs (not helping or being helped along), and whoever
    // is driven by hand with the run key.
    const bool runs = !agent.reducedMobility && agent.helping < 0 &&
                      ((world_.running && doing == "evacuar") || std::abs(agent.drive.y) > 1.5f);

    if (!world_.shaking && agent.next < agent.path.size()) {
        glm::vec2 target = flat(world_.graph.nodes[agent.path[agent.next]]);
        if (glm::distance(position, target) < (runs ? kRunReach : kReach)) {
            agent.node = agent.path[agent.next++];
            if (agent.visited.empty() || agent.visited.back() != agent.node) agent.visited.push_back(agent.node);
            agent.bestDistance = 1e9f;
            agent.stuckSeconds = 0.0f;
            if (world_.alarm &&
                std::find(world_.exits.begin(), world_.exits.end(), agent.node) != world_.exits.end()) {
                agent.evacuated = true;
                agent.evacuationTime = world_.time;
                agent.velocity = glm::vec3(0.0f);
                return;
            }
            if (agent.next < agent.path.size()) target = flat(world_.graph.nodes[agent.path[agent.next]]);
        }
        if (agent.next < agent.path.size()) {
            const float left = glm::distance(position, target);
            float speed = agent.reducedMobility && agent.assisted ? 0.9f : agent.walkSpeed;
            if (agent.helping >= 0) speed = std::min(speed, 0.9f);
            if (runs) speed *= kRunFactor;
            for (const auto& smoke : world_.smoke)
                if (glm::distance(agent.position, smoke.centre) < smoke.radius) speed *= 0.6f;
            if (left > 1e-4f) desired = (target - position) / left * speed;

            // No progress for a while: go back to the last waypoint and try again.
            if (left < agent.bestDistance - 0.2f) {
                agent.bestDistance = left;
                agent.stuckSeconds = 0.0f;
            } else if ((agent.stuckSeconds += dt) > 6.0f) {
                agent.path.insert(agent.path.begin() + static_cast<long>(agent.next), agent.node);
                agent.bestDistance = 1e9f;
                agent.stuckSeconds = 0.0f;
            }
        }
    }

    if (!world_.shaking)  // zero unless somebody is driving it
        desired += glm::vec2(std::sin(agent.heading), std::cos(agent.heading)) * (agent.drive.y * agent.walkSpeed);

    // Avoidance: slow down in a crowd, move away from neighbours and step to the right.
    int close = 0;
    glm::vec2 push(0.0f);
    for (const auto& other : world_.agents) {
        if (&other == &agent || other.evacuated) continue;
        const glm::vec2 away = position - flat(other.position);
        const float d = glm::length(away);
        if (d < 1.5f) ++close;
        if (d < 0.9f && d > 1e-4f) push += away / d * (0.9f - d);
    }
    if (close >= 3) agent.congestedSeconds += dt;
    for (const auto& smoke : world_.smoke)
        if (glm::distance(agent.position, smoke.centre) < smoke.radius) {
            agent.smokeSeconds += dt;
            break;
        }
    if (glm::length(desired) > 0.0f) {
        desired /= 1.0f + 0.12f * static_cast<float>(close);
        const glm::vec2 right(-desired.y, desired.x);
        desired += push * 1.2f + right * std::min(glm::length(push), 0.5f);
    }
    const float top = runs ? kMaxRunSpeed : kMaxSpeed;
    if (glm::length(desired) > top) desired *= top / glm::length(desired);

    glm::vec2 velocity = flat(agent.velocity);
    glm::vec2 change = desired - velocity;
    const float limit = (runs ? kRunAcceleration : kAcceleration) * dt;
    if (glm::length(change) > limit) change *= limit / glm::length(change);
    velocity += change;

    const glm::vec2 before = position;
    position += velocity * dt;
    resolveCircle(position, kAgentRadius, grid_, world_.obstacles);
    agent.distance += glm::distance(before, position);
    // Turn towards where it walks, not instantly; a manual agent keeps the heading it was given.
    if (doing != "manual" && glm::length(velocity) > 0.15f) {
        const float wanted = std::atan2(velocity.x, velocity.y);
        const float left = std::atan2(std::sin(wanted - agent.heading), std::cos(wanted - agent.heading));
        agent.heading += std::clamp(left, -5.0f * dt, 5.0f * dt);
    }
    agent.velocity = {velocity.x, 0.0f, velocity.y};
    agent.position = {position.x, 0.0f, position.y};
}

// Every passage costs more the deeper it is in smoke and the more people stand along it.
void Simulation::updateRisk() {
    bool changed = false;
    for (auto& edge : world_.graph.edges) {
        const glm::vec2 a = flat(world_.graph.nodes[edge.from]), b = flat(world_.graph.nodes[edge.to]);
        float risk = 0.0f;
        for (const auto& smoke : world_.smoke)
            risk += kSmokeRisk * std::max(0.0f, 1.0f - distanceToSegment(flat(smoke.centre), a, b) / smoke.radius);
        int people = 0;
        for (const auto& agent : world_.agents)
            people += !agent.evacuated && distanceToSegment(flat(agent.position), a, b) < kCrowdReach;
        risk += kCrowdRisk * static_cast<float>(people) / std::max(glm::distance(a, b), 1.0f);
        if (std::abs(risk - edge.risk) > kRiskChange) {
            edge.risk = risk;
            changed = true;
        }
    }
    if (changed) ++world_.graphVersion;
}

// Bodies cannot overlap: split the overlap between the two, then keep them out of the walls.
// shortcut: every pair is checked; use a grid of agents above a few hundred of them.
void Simulation::separate() {
    const size_t n = world_.agents.size();
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = i + 1; j < n; ++j) {
            Agent& a = world_.agents[i];
            Agent& b = world_.agents[j];
            if (a.evacuated || b.evacuated) continue;
            glm::vec2 pa = flat(a.position), pb = flat(b.position);
            const float d = glm::distance(pa, pb);
            // Counted when bodies start to overlap; counted again only after moving 10 cm apart.
            if (d < 2 * kAgentRadius - 0.005f && !touching_[i * n + j]) {
                ++a.collisions;
                ++b.collisions;
                touching_[i * n + j] = true;
            } else if (d > 2 * kAgentRadius + 0.1f) {
                touching_[i * n + j] = false;
            }
            if (d >= 2 * kAgentRadius) continue;
            const glm::vec2 axis = d > 1e-4f ? (pa - pb) / d : glm::vec2(1.0f, 0.0f);
            const glm::vec2 half = axis * ((2 * kAgentRadius - d) * 0.5f);
            pa += half;
            pb -= half;
            resolveCircle(pa, kAgentRadius, grid_, world_.obstacles);
            resolveCircle(pb, kAgentRadius, grid_, world_.obstacles);
            a.position = {pa.x, 0.0f, pa.y};
            b.position = {pb.x, 0.0f, pb.y};
        }
    }
}

bool Simulation::finished() const { return world_.alarm && evacuated() == static_cast<int>(world_.agents.size()); }

int Simulation::evacuated() const {
    int n = 0;
    for (const auto& agent : world_.agents) n += agent.evacuated;
    return n;
}

double Simulation::congestionSeconds() const {
    double total = 0.0;
    for (const auto& agent : world_.agents) total += agent.congestedSeconds;
    return total;
}

int Simulation::collisions() const {
    int total = 0;
    for (const auto& agent : world_.agents) total += agent.collisions;
    return total / 2;
}
