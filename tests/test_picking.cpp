#include <cstdlib>
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "physics/Picking.h"
#include "render/Cameras.h"
#include "render/Pipeline.h"

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

static bool near(float a, float b, float eps = 1e-3f) { return std::abs(a - b) < eps; }
static bool near(const glm::vec3& a, const glm::vec3& b, float eps = 1e-3f) { return glm::length(a - b) < eps; }

int main() {
    const int w = 800, h = 600;
    const glm::mat4 I(1.0f);
    const glm::mat4 P = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 100.0f);

    // Hand-computable pipeline: fov 90, aspect 1, point (1, 0, -2).
    const PipelineTrace t = tracePoint({1, 0, -2}, I, I, P, 600, 600);
    CHECK(near(t.clip.w, 2.0f));
    CHECK(near(t.ndc.x, 0.5f) && near(t.ndc.y, 0.0f));
    CHECK(near(t.window.x, 450.0f) && near(t.window.y, 300.0f));
    CHECK(t.insideClip);
    CHECK(!tracePoint({0, 0, 2}, I, I, P, 600, 600).insideClip);  // behind the eye
    CHECK(!tracePoint({9, 0, -2}, I, I, P, 600, 600).insideClip);

    // The centre pixel looks straight ahead.
    CHECK(near(rayFromPixel(300, 300, 600, 600, I, P).direction, {0, 0, -1}));

    // Round trip in both projections: project a point, cast a ray through that pixel, get it back.
    OrbitCamera camera({0, 1, 0}, 10.0f);
    const glm::vec3 point(1.3f, 0.4f, -0.8f);
    for (bool ortho : {false, true}) {
        camera.orthographic = ortho;
        const glm::mat4 V = camera.view();
        const glm::mat4 projection = camera.projection(static_cast<float>(w) / h);
        const PipelineTrace trace = tracePoint(point, I, V, projection, w, h);
        // Mouse pixels start at the top, OpenGL window coordinates at the bottom.
        const Ray ray = rayFromPixel(trace.window.x, h - trace.window.y, w, h, V, projection);
        const float along = glm::dot(point - ray.origin, ray.direction);
        CHECK(near(ray.origin + ray.direction * along, point));
        if (ortho) CHECK(near(ray.direction, rayFromPixel(10, 10, w, h, V, projection).direction));
    }

    // Triangle: hit, miss, and nothing behind the origin.
    const glm::vec3 a(-1, -1, -3), b(1, -1, -3), c(0, 1, -3);
    const Ray forward{{0, 0, 0}, {0, 0, -1}, 100.0f};
    CHECK(near(intersectTriangle(forward, a, b, c).value(), 3.0f));
    CHECK(!intersectTriangle({{5, 0, 0}, {0, 0, -1}, 100.0f}, a, b, c));
    CHECK(!intersectTriangle({{0, 0, 0}, {0, 0, 1}, 100.0f}, a, b, c));

    // The nearest object wins; its front face, point and closest vertex are reported.
    const std::vector<SceneObject> objects = {makeBox("far", {0, 0, -8}, {2, 2, 2}, {1, 1, 1}),
                                              makeBox("near", {0, 0, -4}, {2, 2, 2}, {1, 1, 1})};
    const Ray off{{0.9f, 0.8f, 0}, {0, 0, -1}, 100.0f};
    const auto hit = pick(objects, unitCube(), off);
    CHECK(hit && hit->object == 1);
    CHECK(near(hit->point, {0.9f, 0.8f, -3}));
    CHECK(hit->triangle >= 0 && hit->triangle < 12);
    const glm::vec3 vertex = glm::vec3(objects[1].model() * glm::vec4(unitCube()[hit->vertex].position, 1.0f));
    CHECK(near(vertex, {1, 1, -3}));
    CHECK(!pick(objects, unitCube(), {{5, 5, 0}, {0, 0, -1}, 100.0f}));
    CHECK(!pick(objects, unitCube(), {{0, 0, 0}, {0, 0, -1}, 2.0f}));  // beyond the far plane

    std::cout << "ok\n";
}
