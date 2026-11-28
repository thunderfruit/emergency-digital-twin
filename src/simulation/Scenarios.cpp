#include "simulation/Scenarios.h"

#include <algorithm>
#include <cmath>

namespace {

void emergencyLighting(World& world) {
    setGroup(world.lights, Light::Group::Main, false);
    setGroup(world.lights, Light::Group::Emergency, true);
    world.log("apagon: luces de emergencia");
}

class NoScenario : public IScenario {
public:
    const char* name() const override { return "sin emergencia"; }
    void start(World&) override {}
    void step(World&, double) override {}
};

class AlarmScenario : public IScenario {
public:
    const char* name() const override { return "alarma"; }
    void start(World& world) override { world.alarm = true; }
    void step(World&, double) override {}
};

// Smoke grows around the origin; passages near the flames close.
class FireScenario : public IScenario {
public:
    explicit FireScenario(const glm::vec3& origin) : origin_(origin) {}
    const char* name() const override { return "incendio"; }
    void start(World& world) override {
        since_ = world.time;  // it may start in the middle of another emergency
        world.alarm = true;
        world.smoke = {{origin_, 1.0f}};
        world.log("incendio");
        closeNear(world, 3.0f);  // at once, so what is reported about trapped people is true from the start
    }
    void step(World& world, double dt) override {
        Smoke& smoke = world.smoke[0];
        smoke.radius = std::min(smoke.radius + 0.25f * static_cast<float>(dt), 14.0f);
        if (!dark_ && world.time >= since_ + 5.0) {
            emergencyLighting(world);
            dark_ = true;
        }
    }

private:
    // Blocks every passage that comes within `reach` metres of the flames.
    void closeNear(World& world, float reach) const {
        const glm::vec2 fire(origin_.x, origin_.z);
        for (int i = 0; i < static_cast<int>(world.graph.edges.size()); ++i) {
            const glm::vec3 a = world.graph.nodes[world.graph.edges[i].from], b = world.graph.nodes[world.graph.edges[i].to];
            const glm::vec2 from(a.x, a.z), segment = glm::vec2(b.x, b.z) - from;
            const float length2 = glm::dot(segment, segment);
            const float t = length2 > 0 ? std::clamp(glm::dot(fire - from, segment) / length2, 0.0f, 1.0f) : 0.0f;
            if (glm::distance(fire, from + segment * t) < reach) world.setBlocked(i, true);
        }
    }

    glm::vec3 origin_;
    double since_ = 0.0;
    bool dark_ = false;
};

// Shaking stops people for a few seconds, then two random passages are left blocked by debris.
class EarthquakeScenario : public IScenario {
public:
    const char* name() const override { return "sismo"; }
    void start(World& world) override {
        since_ = world.time;
        world.alarm = true;
        world.shaking = true;
        world.log("sismo");
    }
    void step(World& world, double) override {
        if (done_ || world.time < since_ + 6.0) return;
        done_ = true;
        world.shaking = false;
        emergencyLighting(world);
        int blocked = 0;
        for (int tries = 0; blocked < 2 && tries < 100 && !world.graph.edges.empty(); ++tries) {
            const auto edge = static_cast<size_t>(world.uniform() * (world.graph.edges.size() - 1) + 0.5f);
            if (world.graph.edges[edge].blocked) continue;
            world.setBlocked(static_cast<int>(edge), true);
            ++blocked;
        }
    }

private:
    double since_ = 0.0;
    bool done_ = false;
};

// More people than usual and a cart that keeps crossing the corridor.
class CrowdScenario : public IScenario {
public:
    const char* name() const override { return "congestion"; }
    void start(World& world) override {
        world.alarm = true;
        cart_ = {world.cartSpot.x, world.cartSpot.z};
        world.obstacles = {box(0.0f)};
        world.log("congestion con obstaculo movil");
    }
    void step(World& world, double) override {
        // Crosses back and forth, always leaving room on one side of the 5 m corridor.
        world.obstacles[0] = box(1.6f * std::sin(static_cast<float>(world.time) * 0.5f));
    }

private:
    Box2 box(float offset) const {
        return {{cart_.x - 0.4f, cart_.y + offset - 0.4f}, {cart_.x + 0.4f, cart_.y + offset + 0.4f}};
    }
    glm::vec2 cart_{0.0f};
};

}  // namespace

std::unique_ptr<IScenario> makeScenario(ScenarioKind kind, const Params& params) {
    switch (kind) {
        case ScenarioKind::Alarm: return std::make_unique<AlarmScenario>();
        case ScenarioKind::Fire: return std::make_unique<FireScenario>(params.origin);
        case ScenarioKind::Earthquake: return std::make_unique<EarthquakeScenario>();
        case ScenarioKind::Crowd: return std::make_unique<CrowdScenario>();
        default: return std::make_unique<NoScenario>();
    }
}
