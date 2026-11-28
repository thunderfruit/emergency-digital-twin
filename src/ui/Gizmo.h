#pragma once
#include <array>
#include <vector>
#include <glm/glm.hpp>

#include "physics/Picking.h"
#include "render/Camera.h"
#include "render/Pipeline.h"
#include "scene/SceneObject.h"

enum class GizmoMode { None, Translate, Rotate, Scale };

// One polyline per axis (X, Y, Z) in world space: segments, or circles when rotating.
using GizmoHandles = std::array<std::vector<glm::vec3>, 3>;

// Handle length that looks about the same size at any distance.
float gizmoSize(const Camera& camera, const glm::vec3& position);
GizmoHandles gizmoHandles(const SceneObject& object, GizmoMode mode, float size);

// Axis whose handle is within `tolerance` pixels of the cursor (origin top left), or -1.
int pickHandle(const GizmoHandles& handles, const glm::vec2& pixel, const glm::mat4& view,
               const glm::mat4& projection, int width, int height, float tolerance);

// Applies to `object` the drag from the ray where it was grabbed to the current ray, starting
// from `start`. Move and rotate use world axes; scale uses the object's own axes (no shear).
// False, leaving the object as it was, when the view gives no usable answer.
bool dragGizmo(SceneObject& object, const SceneObject& start, GizmoMode mode, int axis, const Ray& grabbed,
               const Ray& current);
