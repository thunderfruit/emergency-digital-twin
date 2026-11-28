#include "physics/Picking.h"

#include <cmath>

Ray rayFromPixel(float x, float y, int width, int height, const glm::mat4& view, const glm::mat4& projection) {
    // Pixel to NDC (y flips), then undo projection and view for a point on the near and far planes.
    const float ndcX = 2.0f * x / width - 1.0f;
    const float ndcY = 1.0f - 2.0f * y / height;
    const glm::mat4 inverse = glm::inverse(projection * view);
    glm::vec4 nearPoint = inverse * glm::vec4(ndcX, ndcY, -1.0f, 1.0f);
    glm::vec4 farPoint = inverse * glm::vec4(ndcX, ndcY, 1.0f, 1.0f);
    nearPoint /= nearPoint.w;
    farPoint /= farPoint.w;
    const glm::vec3 span = glm::vec3(farPoint - nearPoint);
    return {glm::vec3(nearPoint), glm::normalize(span), glm::length(span)};
}

std::optional<float> intersectTriangle(const Ray& ray, const glm::vec3& a, const glm::vec3& b, const glm::vec3& c) {
    const glm::vec3 e1 = b - a, e2 = c - a;
    const glm::vec3 p = glm::cross(ray.direction, e2);
    const float det = glm::dot(e1, p);
    if (std::abs(det) < 1e-8f) return std::nullopt;  // parallel
    const glm::vec3 s = ray.origin - a;
    const float u = glm::dot(s, p) / det;
    if (u < 0.0f || u > 1.0f) return std::nullopt;
    const glm::vec3 q = glm::cross(s, e1);
    const float v = glm::dot(ray.direction, q) / det;
    if (v < 0.0f || u + v > 1.0f) return std::nullopt;
    const float t = glm::dot(e2, q) / det;
    if (t < 0.0f) return std::nullopt;
    return t;
}

std::optional<Hit> pick(const std::vector<SceneObject>& objects, const std::vector<Vertex>& mesh, const Ray& ray) {
    std::optional<Hit> best;
    for (size_t o = 0; o < objects.size(); ++o) {
        const glm::mat4 model = objects[o].model();
        for (size_t i = 0; i + 2 < mesh.size(); i += 3) {
            glm::vec3 corner[3];
            for (int k = 0; k < 3; ++k)
                corner[k] = glm::vec3(model * glm::vec4(mesh[i + k].position, 1.0f));
            const auto t = intersectTriangle(ray, corner[0], corner[1], corner[2]);
            if (!t || *t > ray.length || (best && *t >= best->distance)) continue;

            const glm::vec3 point = ray.origin + ray.direction * *t;
            int closest = 0;
            for (int k = 1; k < 3; ++k)
                if (glm::distance(point, corner[k]) < glm::distance(point, corner[closest])) closest = k;
            best = Hit{static_cast<int>(o), static_cast<int>(i / 3), static_cast<int>(i) + closest, *t, point};
        }
    }
    return best;
}
