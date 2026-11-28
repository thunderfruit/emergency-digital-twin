#pragma once
#include <optional>
#include <vector>

#include "physics/Picking.h"
#include "render/Effects.h"
#include "render/Camera.h"
#include "scene/Floor3.h"
#include "scene/SceneObject.h"
#include "ui/Gizmo.h"

struct Selection {
    glm::vec2 pixel{0.0f};  // clicked, from the top left
    Ray ray;
    std::optional<Hit> hit;
    glm::vec3 local{0.0f};  // hit point in object coordinates, so it follows the object when moved
};

// What the debug view and the gizmo are doing.
struct Tools {
    GizmoMode gizmo = GizmoMode::None;
    bool normals = false;
    bool tangents = false;
    EffectSettings effects;
    bool frozen = false;      // a camera frustum kept to be looked at from another camera
    glm::mat4 frozenVP{1.0f};
};

struct RouteState {
    int start = 0;
    bool useAStar = true;
    std::vector<int> nodes;  // empty: no way out
    float length = 0.0f;     // metres
    int expanded = 0;
};

// Inspector mode: the right panel plus the selection and gizmo overlay. Values follow the current camera.
void drawInspector(Camera& camera, Tools& tools, const Selection& selection,
                   const std::vector<SceneObject>& objects, int width, int height);
