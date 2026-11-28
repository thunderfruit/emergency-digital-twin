#include "ui/Gizmo.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <glm/gtc/constants.hpp>

namespace {

glm::vec3 unit(int axis) {
    glm::vec3 v(0.0f);
    v[axis] = 1.0f;
    return v;
}

// Parameter s of the point origin + s * axis closest to the ray.
std::optional<float> alongAxis(const glm::vec3& origin, const glm::vec3& axis, const Ray& ray) {
    const float b = glm::dot(axis, ray.direction);
    const float denominator = 1.0f - b * b;
    if (denominator < 1e-3f) return std::nullopt;  // looking down the axis
    const glm::vec3 r = origin - ray.origin;
    return (b * glm::dot(ray.direction, r) - glm::dot(axis, r)) / denominator;
}

// Vector from the centre to where the ray crosses the plane perpendicular to the axis.
std::optional<glm::vec3> onPlane(const glm::vec3& centre, const glm::vec3& normal, const Ray& ray) {
    const float facing = glm::dot(ray.direction, normal);
    if (std::abs(facing) < 0.05f) return std::nullopt;  // ring seen edge on
    const float t = glm::dot(centre - ray.origin, normal) / facing;
    const glm::vec3 v = ray.origin + t * ray.direction - centre;
    if (glm::length(v) < 1e-4f) return std::nullopt;
    return v;
}

}  // namespace

float gizmoSize(const Camera& camera, const glm::vec3& position) {
    if (camera.orthographic) return 0.15f * camera.focusDistance();
    return 0.15f * std::abs((camera.view() * glm::vec4(position, 1.0f)).z);
}

GizmoHandles gizmoHandles(const SceneObject& object, GizmoMode mode, float size) {
    GizmoHandles handles;
    for (int axis = 0; axis < 3; ++axis) {
        if (mode == GizmoMode::Rotate) {
            const glm::vec3 u = unit((axis + 1) % 3), v = unit((axis + 2) % 3);
            for (int i = 0; i <= 48; ++i) {
                const float a = glm::two_pi<float>() * i / 48.0f;
                handles[axis].push_back(object.position + size * (u * std::cos(a) + v * std::sin(a)));
            }
        } else if (mode != GizmoMode::None) {
            const glm::vec3 direction = mode == GizmoMode::Scale ? object.rotation * unit(axis) : unit(axis);
            handles[axis] = {object.position, object.position + size * direction};
        }
    }
    return handles;
}

int pickHandle(const GizmoHandles& handles, const glm::vec2& pixel, const glm::mat4& view,
               const glm::mat4& projection, int width, int height, float tolerance) {
    int best = -1;
    float bestDistance = tolerance;
    for (int axis = 0; axis < 3; ++axis) {
        for (size_t i = 0; i + 1 < handles[axis].size(); ++i) {
            const PipelineTrace a = tracePoint(handles[axis][i], glm::mat4(1.0f), view, projection, width, height);
            const PipelineTrace b = tracePoint(handles[axis][i + 1], glm::mat4(1.0f), view, projection, width, height);
            if (a.clip.w <= 0.0f || b.clip.w <= 0.0f) continue;
            const glm::vec2 from(a.window.x, height - a.window.y), to(b.window.x, height - b.window.y);
            const glm::vec2 segment = to - from;
            const float length2 = glm::dot(segment, segment);
            const float t = length2 > 0.0f ? std::clamp(glm::dot(pixel - from, segment) / length2, 0.0f, 1.0f) : 0.0f;
            const float distance = glm::length(pixel - (from + t * segment));
            if (distance < bestDistance) {
                bestDistance = distance;
                best = axis;
            }
        }
    }
    return best;
}

bool dragGizmo(SceneObject& object, const SceneObject& start, GizmoMode mode, int axis, const Ray& grabbed,
               const Ray& current) {
    if (axis < 0 || axis > 2 || mode == GizmoMode::None) return false;
    if (mode == GizmoMode::Rotate) {
        const glm::vec3 normal = unit(axis);
        const auto from = onPlane(start.position, normal, grabbed);
        const auto to = onPlane(start.position, normal, current);
        if (!from || !to) return false;
        const float angle = std::atan2(glm::dot(glm::cross(*from, *to), normal), glm::dot(*from, *to));
        object.rotation = glm::normalize(glm::angleAxis(angle, normal) * start.rotation);
        return true;
    }
    const glm::vec3 direction = mode == GizmoMode::Scale ? start.rotation * unit(axis) : unit(axis);
    const auto from = alongAxis(start.position, direction, grabbed);
    const auto to = alongAxis(start.position, direction, current);
    if (!from || !to) return false;
    if (mode == GizmoMode::Translate) {
        object.position = start.position + direction * (*to - *from);
    } else {
        if (std::abs(*from) < 1e-3f) return false;  // grabbed at the centre
        object.scale[axis] = std::max(start.scale[axis] * (*to / *from), 0.05f);
    }
    return true;
}
