#include <cstdlib>
#include <iostream>
#include <glm/glm.hpp>

#include "scene/Floor3.h"
#include "simulation/World.h"

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

static int on(const World& w, Light::Group group) {
    int count = 0;
    for (const auto& light : w.lights) count += light.group == group && light.enabled;
    return count;
}

int main() {
    World world;
    world.lights = makeFloor3().lights;
    CHECK(world.lights.size() <= Light::kMax);

    int types[3] = {0, 0, 0};
    for (const auto& light : world.lights) {
        ++types[static_cast<int>(light.type)];
        if (light.type == Light::Type::Spot) CHECK(light.innerCutoffDegrees < light.outerCutoffDegrees);
        if (light.type != Light::Type::Point) CHECK(std::abs(glm::length(light.direction) - 1.0f) < 1e-4f);
    }
    CHECK(types[0] > 0 && types[1] > 0 && types[2] > 0);  // directional, point and spot

    // Normal day: sun and ceiling on, emergency off.
    CHECK(on(world, Light::Group::Sun) > 0 && on(world, Light::Group::Main) > 0);
    CHECK(on(world, Light::Group::Emergency) == 0);

    // Blackout with emergency lights: each switch only touches its own group.
    const int sun = on(world, Light::Group::Sun);
    setGroup(world.lights, Light::Group::Main, false);
    setGroup(world.lights, Light::Group::Emergency, true);
    CHECK(on(world, Light::Group::Main) == 0);
    CHECK(on(world, Light::Group::Emergency) > 0);
    CHECK(on(world, Light::Group::Sun) == sun);

    toggleGroup(world.lights, Light::Group::Main);
    CHECK(on(world, Light::Group::Main) > 0);

    std::cout << "ok\n";
}
