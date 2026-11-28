#include "render/DebugGeometry.h"

#include <glm/gtc/matrix_access.hpp>

std::array<glm::vec3, 8> frustumCorners(const glm::mat4& viewProjection) {
    // The corners of the NDC cube, taken back to world space.
    const glm::mat4 inverse = glm::inverse(viewProjection);
    const glm::vec2 square[] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    std::array<glm::vec3, 8> corners{};
    for (int i = 0; i < 8; ++i) {
        const glm::vec4 p = inverse * glm::vec4(square[i % 4], i < 4 ? -1.0f : 1.0f, 1.0f);
        corners[i] = glm::vec3(p) / p.w;
    }
    return corners;
}

std::array<glm::vec4, 6> frustumPlanes(const glm::mat4& viewProjection) {
    // Gribb-Hartmann: -w <= x <= w becomes (row3 + row0).p >= 0 and (row3 - row0).p >= 0.
    const glm::vec4 w = glm::row(viewProjection, 3);
    std::array<glm::vec4, 6> planes{};
    for (int i = 0; i < 6; ++i) {
        const glm::vec4 axis = glm::row(viewProjection, i / 2);
        planes[i] = i % 2 == 0 ? w + axis : w - axis;
        planes[i] /= glm::length(glm::vec3(planes[i]));
    }
    return planes;
}

namespace {

// Signed value against clip plane i, positive inside: w + x, w - x, w + y, ...
float inside(const glm::vec4& clip, int plane) {
    const float value = clip[plane / 2];
    return plane % 2 == 0 ? clip.w + value : clip.w - value;
}

}  // namespace

Containment classify(const glm::mat4& model, const glm::mat4& viewProjection) {
    const glm::mat4 mvp = viewProjection * model;
    int outsideCount[6] = {};
    bool allInside = true;
    for (int i = 0; i < 8; ++i) {
        const glm::vec4 clip = mvp * glm::vec4((i & 1) ? 0.5f : -0.5f, (i & 2) ? 0.5f : -0.5f,
                                               (i & 4) ? 0.5f : -0.5f, 1.0f);
        for (int plane = 0; plane < 6; ++plane) {
            if (inside(clip, plane) < 0.0f) {
                ++outsideCount[plane];
                allInside = false;
            }
        }
    }
    // Conservative: a box near a frustum edge can be reported as crossing while being outside.
    for (int count : outsideCount)
        if (count == 8) return Containment::Outside;
    return allInside ? Containment::Inside : Containment::Crossing;
}

std::vector<glm::vec3> clipTriangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c,
                                    const glm::mat4& viewProjection) {
    std::vector<glm::vec3> polygon = {a, b, c};
    for (int plane = 0; plane < 6 && !polygon.empty(); ++plane) {
        std::vector<glm::vec3> kept;
        for (size_t i = 0; i < polygon.size(); ++i) {
            const glm::vec3 from = polygon[i], to = polygon[(i + 1) % polygon.size()];
            const float d0 = inside(viewProjection * glm::vec4(from, 1.0f), plane);
            const float d1 = inside(viewProjection * glm::vec4(to, 1.0f), plane);
            if (d0 >= 0.0f) kept.push_back(from);
            // Clip coordinates are linear in world position, so the same t works in world space.
            if ((d0 >= 0.0f) != (d1 >= 0.0f)) kept.push_back(glm::mix(from, to, d0 / (d0 - d1)));
        }
        polygon = kept;
    }
    return polygon;
}

glm::vec3 worldNormal(const glm::mat4& model, const glm::vec3& normal) {
    return glm::normalize(glm::transpose(glm::inverse(glm::mat3(model))) * normal);
}

glm::vec3 worldTangent(const glm::mat4& model, const glm::vec3& tangent) {
    return glm::normalize(glm::mat3(model) * tangent);  // tangents lie on the surface: they use M
}

std::vector<LineVertex> debugLines(const std::vector<SceneObject>& objects, bool normals, bool tangents,
                                   const glm::mat4* frozenViewProjection) {
    std::vector<LineVertex> lines;
    const auto add = [&lines](const glm::vec3& a, const glm::vec3& b, const glm::vec3& color) {
        lines.push_back({a, color});
        lines.push_back({b, color});
    };
    for (const auto& object : objects) {
        const glm::mat4 model = object.model();
        if (normals || tangents) {
            for (const auto& v : unitCube()) {
                const glm::vec3 p = glm::vec3(model * glm::vec4(v.position, 1.0f));
                if (normals) add(p, p + 0.3f * worldNormal(model, v.normal), {1.0f, 0.9f, 0.1f});
                if (tangents) add(p, p + 0.3f * worldTangent(model, v.tangent), {1.0f, 0.2f, 0.9f});
            }
        }
        if (frozenViewProjection) {
            const glm::vec3 colors[] = {{0.2f, 1.0f, 0.3f}, {1.0f, 0.8f, 0.0f}, {1.0f, 0.2f, 0.2f}};
            const glm::vec3 color = colors[static_cast<int>(classify(model, *frozenViewProjection))];
            for (int i = 0; i < 8; ++i) {
                for (int bit : {1, 2, 4}) {
                    if (i & bit) continue;
                    const auto corner = [&model](int k) {
                        return glm::vec3(model * glm::vec4((k & 1) ? 0.5f : -0.5f, (k & 2) ? 0.5f : -0.5f,
                                                           (k & 4) ? 0.5f : -0.5f, 1.0f));
                    };
                    add(corner(i), corner(i | bit), color);
                }
            }
        }
    }
    if (frozenViewProjection) {
        const auto c = frustumCorners(*frozenViewProjection);
        for (int i = 0; i < 4; ++i) {
            add(c[i], c[(i + 1) % 4], {0.3f, 0.8f, 1.0f});          // near plane
            add(c[4 + i], c[4 + (i + 1) % 4], {0.4f, 0.4f, 1.0f});  // far plane
            add(c[i], c[4 + i], {1.0f, 1.0f, 1.0f});
        }
    }
    return lines;
}
