#pragma once
#include <array>
#include <vector>
#include <glm/glm.hpp>

#include "scene/CubeMesh.h"
#include "scene/SceneObject.h"

struct LineVertex {
    glm::vec3 position;  // world
    glm::vec3 color;
};

enum class Containment { Inside, Crossing, Outside };

// The 8 corners in world space: near (0-3) then far (4-7), counter-clockwise from bottom left.
std::array<glm::vec3, 8> frustumCorners(const glm::mat4& viewProjection);
// left, right, bottom, top, near, far as (normal, d): inside where dot(normal, p) + d >= 0.
std::array<glm::vec4, 6> frustumPlanes(const glm::mat4& viewProjection);
// Where a unit cube with this model matrix is with respect to the clip volume.
Containment classify(const glm::mat4& model, const glm::mat4& viewProjection);
// Sutherland-Hodgman in clip space; returns the surviving polygon in world space.
std::vector<glm::vec3> clipTriangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c,
                                    const glm::mat4& viewProjection);

glm::vec3 worldNormal(const glm::mat4& model, const glm::vec3& normal);
glm::vec3 worldTangent(const glm::mat4& model, const glm::vec3& tangent);

// Pairs of vertices: normals (yellow), tangents (magenta), frozen frustum and object boxes by clip state.
std::vector<LineVertex> debugLines(const std::vector<SceneObject>& objects, bool normals, bool tangents,
                                   const glm::mat4* frozenViewProjection);
