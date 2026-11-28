#include <cstdlib>
#include <iostream>
#include <glm/glm.hpp>

#include "render/Cameras.h"

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

static bool near(const glm::vec3& a, const glm::vec3& b) { return glm::length(a - b) < 1e-3f; }
static glm::vec3 inView(const Camera& c, const glm::vec3& p) { return glm::vec3(c.view() * glm::vec4(p, 1.0f)); }
static glm::vec3 ndc(const Camera& c, const glm::vec3& viewPoint) {
    const glm::vec4 clip = c.projection(16.0f / 9.0f) * glm::vec4(viewPoint, 1.0f);
    return glm::vec3(clip) / clip.w;
}

static float eyeHeight(const Camera& camera) { return glm::inverse(camera.view())[3].y; }

int main() {
    // No camera goes through the floor.
    {
        FreeCamera walker({0.0f, 1.6f, 0.0f});
        CameraInput down;
        down.move.y = -1.0f;
        for (int i = 0; i < 100; ++i) walker.update(0.1, down);
        CHECK(std::abs(eyeHeight(walker) - kLowestEye) < 1e-3f);
        OrbitCamera orbit({0.0f, 1.0f, 0.0f}, 10.0f);
        CameraInput up;
        up.look.y = 3.0f;  // looking up puts the eye under the target
        orbit.update(0.1, up);
        CHECK(eyeHeight(orbit) >= kLowestEye - 1e-3f);
    }

    // Free: starts looking at -Z, so a point 2 m ahead is at z = -2 in view space.
    FreeCamera free(glm::vec3(0, 1.6f, 5));
    CHECK(near(inView(free, {0, 1.6f, 3}), {0, 0, -2}));
    CameraInput forward;
    forward.move = {0, 0, 1};
    free.update(1.0, forward);
    CHECK(near(free.position(), {0, 1.6f, 2}));  // 3 m/s

    // Looking straight up is clamped, so the view matrix never degenerates.
    CameraInput up;
    up.look = {0, 10.0f};
    free.update(0.1, up);
    CHECK(glm::degrees(free.pitch()) < 89.5f);

    // Orbit: the target stays centred and at the orbit distance, whatever the angle.
    OrbitCamera orbit({1, 0, 1}, 8.0f);
    CameraInput turn;
    turn.look = {1.2f, -0.4f};
    orbit.update(0.1, turn);
    CHECK(near(inView(orbit, {1, 0, 1}), {0, 0, -8}));
    CameraInput zoomIn;
    zoomIn.zoom = 100.0f;
    orbit.update(0.1, zoomIn);
    CHECK(near(inView(orbit, {1, 0, 1}), {0, 0, -1}));  // minimum distance

    // Follow keeps whatever target it is given centred.
    FollowCamera follow;
    follow.setTarget({4, 1, -2});
    CHECK(std::abs(inView(follow, {4, 1, -2}).x) < 1e-3f);
    CHECK(std::abs(inView(follow, {4, 1, -2}).y) < 1e-3f);

    // Top-down: straight below is centred and world -Z is up on screen.
    TopDownCamera top({0, 0, 0}, 20.0f);
    CHECK(near(inView(top, {0, 0, 0}), {0, 0, -20}));
    CHECK(inView(top, {0, 0, -1}).y > 0.9f);

    // Perspective shrinks with depth; orthographic does not.
    CHECK(ndc(free, {1, 0, -2}).x > ndc(free, {1, 0, -4}).x);
    const float perspectiveAtFocus = ndc(orbit, {0.3f, 0, -1}).x;
    orbit.orthographic = true;
    CHECK(std::abs(ndc(orbit, {1, 0, -2}).x - ndc(orbit, {1, 0, -4}).x) < 1e-4f);
    // Switching projection keeps the framing at the focus distance.
    CHECK(std::abs(ndc(orbit, {0.3f, 0, -1}).x - perspectiveAtFocus) < 1e-4f);

    std::cout << "ok\n";
}
