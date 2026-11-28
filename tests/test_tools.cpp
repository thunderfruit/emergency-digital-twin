#include <cstdlib>
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "render/DebugGeometry.h"
#include "ui/Gizmo.h"

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

static bool near(float a, float b) { return std::abs(a - b) < 1e-3f; }
static bool near(const glm::vec3& a, const glm::vec3& b) { return glm::length(a - b) < 1e-3f; }

int main() {
    // Model matrix is T * R * S: scale first, then rotate, then move.
    SceneObject box = makeBox("b", {10, 0, 0}, {2, 1, 1}, {1, 1, 1});
    box.rotation = glm::angleAxis(glm::radians(90.0f), glm::vec3(0, 1, 0));
    CHECK(near(glm::vec3(box.model() * glm::vec4(0.5f, 0, 0, 1)), {10, 0, -1}));

    // Frustum of fov 90, aspect 1, near 1, far 10.
    const glm::mat4 VP = glm::perspective(glm::radians(90.0f), 1.0f, 1.0f, 10.0f);
    const auto corners = frustumCorners(VP);
    CHECK(near(corners[0], {-1, -1, -1}));
    CHECK(near(corners[6], {10, 10, -10}));
    for (const auto& plane : frustumPlanes(VP)) {
        CHECK(glm::dot(glm::vec3(plane), glm::vec3(0, 0, -5)) + plane.w > 0);  // inside
        CHECK(near(glm::length(glm::vec3(plane)), 1.0f));
    }

    const auto cubeAt = [](const glm::vec3& p) { return makeBox("c", p, {1, 1, 1}, {1, 1, 1}).model(); };
    CHECK(classify(cubeAt({0, 0, -5}), VP) == Containment::Inside);
    CHECK(classify(cubeAt({0, 0, 5}), VP) == Containment::Outside);
    CHECK(classify(cubeAt({5, 0, -5}), VP) == Containment::Crossing);

    // Clipping a triangle: kept, removed, and cut into a quad when one vertex is out.
    CHECK(clipTriangle({-1, 0, -5}, {1, 0, -5}, {0, 1, -5}, VP).size() == 3);
    CHECK(clipTriangle({20, 0, -5}, {22, 0, -5}, {21, 1, -5}, VP).empty());
    const auto quad = clipTriangle({-1, 0, -5}, {20, 0, -5}, {-1, 1, -5}, VP);
    CHECK(quad.size() == 4);
    for (const auto& p : quad) CHECK(p.x <= -p.z + 1e-3f);  // right plane: x <= -z

    // Normals use the normal matrix, so they stay perpendicular to the tangents under any scale.
    SceneObject slab = makeBox("s", {0, 0, 0}, {4, 0.2f, 3}, {1, 1, 1});
    slab.rotation = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1, 1, 0)));
    for (const auto& v : unitCube()) {
        const glm::vec3 n = worldNormal(slab.model(), v.normal);
        const glm::vec3 t = worldTangent(slab.model(), v.tangent);
        CHECK(near(glm::length(n), 1.0f));
        CHECK(std::abs(glm::dot(n, t)) < 1e-3f);
    }

    const auto down = [](float x, float z) { return Ray{{x, 10, z}, {0, -1, 0}, 100}; };
    const SceneObject start = makeBox("g", {0, 0, 0}, {1, 1, 1}, {1, 1, 1});

    // Translate along X: moves by what the cursor moved along that axis only.
    SceneObject moved = start;
    CHECK(dragGizmo(moved, start, GizmoMode::Translate, 0, down(1, 0), down(3, 0.5f)));
    CHECK(near(moved.position, {2, 0, 0}));
    // An axis seen end on gives no information: leave the object alone.
    CHECK(!dragGizmo(moved, start, GizmoMode::Translate, 1, down(1, 0), down(3, 0)));

    // Rotate about Y: +X goes to -Z, a positive quarter turn.
    SceneObject turned = start;
    CHECK(dragGizmo(turned, start, GizmoMode::Rotate, 1, down(1, 0), down(0, -1)));
    CHECK(near(turned.rotation * glm::vec3(1, 0, 0), {0, 0, -1}));

    // Scale along local X: twice as far from the centre, twice as big; never zero or negative.
    SceneObject scaled = start;
    CHECK(dragGizmo(scaled, start, GizmoMode::Scale, 0, down(1, 0), down(2, 0)));
    CHECK(near(scaled.scale, {2, 1, 1}));
    CHECK(dragGizmo(scaled, start, GizmoMode::Scale, 0, down(1, 0), down(-3, 0)));
    CHECK(scaled.scale.x > 0.0f);

    // Choosing a handle on screen.
    const glm::mat4 V = glm::lookAt(glm::vec3(0, 10, 0), glm::vec3(0), glm::vec3(0, 0, -1));
    const glm::mat4 P = glm::perspective(glm::radians(60.0f), 1.0f, 0.1f, 100.0f);
    const auto handles = gizmoHandles(start, GizmoMode::Translate, 2.0f);
    const PipelineTrace tip = tracePoint({1.5f, 0, 0}, glm::mat4(1.0f), V, P, 600, 600);
    CHECK(pickHandle(handles, {tip.window.x, 600 - tip.window.y}, V, P, 600, 600, 10.0f) == 0);
    CHECK(pickHandle(handles, {20, 20}, V, P, 600, 600, 10.0f) == -1);

    std::cout << "ok\n";
}
