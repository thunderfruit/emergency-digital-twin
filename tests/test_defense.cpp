// Every number of docs/MATH_DEFENSE.md, computed by the program's own code.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>

#include "animation/Animator.h"
#include "animation/AvatarMesh.h"
#include "navigation/Route.h"
#include "physics/Picking.h"
#include "render/Cameras.h"
#include "render/DebugGeometry.h"
#include "render/Pipeline.h"
#include "scene/SceneObject.h"

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

static bool near(float a, float b, float eps = 1e-3f) { return std::abs(a - b) < eps; }
static bool near(const glm::vec3& a, const glm::vec3& b, float eps = 1e-3f) { return glm::length(a - b) < eps; }

int main() {
    // 1 to 3: one vertex through the whole pipeline.
    SceneObject box = makeBox("b", {2, 0, -3}, {2, 1, 1}, {1, 1, 1});
    box.rotation = glm::angleAxis(glm::radians(90.0f), glm::vec3(0, 1, 0));
    FreeCamera camera({0.0f, 1.6f, 5.0f});
    const glm::mat4 P = camera.projection(1280.0f / 720.0f);
    const PipelineTrace t = tracePoint({0.5f, 0.5f, 0.5f}, box.model(), camera.view(), P, 1280, 720);
    CHECK(near(glm::vec3(t.world), {2.5f, 0.5f, -4.0f}));
    CHECK(near(glm::vec3(t.view), {2.5f, -1.1f, -9.0f}));
    CHECK(near(t.clip.x, 2.4357f) && near(t.clip.y, -1.9053f) && near(t.clip.z, 8.8089f) && near(t.clip.w, 9.0f));
    CHECK(near(t.ndc, {0.2706f, -0.2117f, 0.9788f}));
    CHECK(near(t.window.x, 813.2f, 0.1f) && near(t.window.y, 283.8f, 0.1f));

    // 4: the pixel back to a ray.
    const Ray ray = rayFromPixel(813.2f, 720.0f - 283.8f, 1280, 720, camera.view(), P);
    CHECK(near(ray.direction, {0.2658f, -0.1170f, -0.9569f}));

    // 5: ray against triangle.
    const auto hit = intersectTriangle({{0.25f, 0.25f, 0.0f}, {0, 0, -1}, 100.0f}, {0, 0, -5}, {1, 0, -5}, {0, 1, -5});
    CHECK(hit && near(*hit, 5.0f));

    // 6: normal matrix under non-uniform scale.
    const glm::mat4 stretched = glm::scale(glm::mat4(1.0f), {2.0f, 1.0f, 1.0f});
    CHECK(near(worldNormal(stretched, glm::normalize(glm::vec3(1, 1, 0))), {0.4472f, 0.8944f, 0.0f}));

    // 7: Blinn-Phong terms.
    const glm::vec3 N(0, 1, 0), L(0.6f, 0.8f, 0.0f), V(0, 1, 0);
    CHECK(near(glm::dot(N, L), 0.8f) && near(std::pow(glm::dot(N, glm::normalize(L + V)), 32.0f), 0.1853f));

    // 8: linear blend skinning at the left elbow, half and half, forearm turned 90 degrees.
    Pose bent;
    bent.rotation[ForearmL] = glm::angleAxis(glm::radians(90.0f), glm::vec3(0, 0, 1));
    const glm::vec3 elbow = restPosition(ForearmL);
    const SkinVertex vertex{elbow + glm::vec3(0.1f, 0, 0), {1, 0, 0}, {1, 1, 1}, 0.0f, {ArmL, ForearmL}, {0.5f, 0.5f}};
    CHECK(near(skinPosition(vertex, skinMatrices(bent)) - elbow, {0.05f, 0.05f, 0.0f}));

    // 9: slerp halfway between 0 and 90 degrees.
    const glm::quat half = glm::slerp(glm::quat(1, 0, 0, 0), glm::angleAxis(glm::radians(90.0f), glm::vec3(0, 0, 1)), 0.5f);
    CHECK(near(glm::degrees(glm::angle(half)), 45.0f));

    // 10: risk-aware cost.
    NavGraph ring;
    ring.nodes = {{0, 0, 0}, {4, 0, 0}, {0, 0, 3}, {4, 0, 3}};
    ring.edges = {{0, 1}, {0, 2}, {2, 3}, {3, 1}};
    ring.edges[0].risk = 3.0f;
    CHECK(near(routeCost(ring, {0, 1}), 16.0f) && near(routeCost(ring, {0, 2, 3, 1}), 10.0f));
}
