#pragma once
#include <string>
#include <vector>

#include "scene/SceneObject.h"

// Scene hierarchy. A node's transform is relative to its parent and carries everything under it.
// Nodes only translate and rotate: scaling stays in the boxes, so nothing gets sheared.
struct SceneNode {
    std::string name;
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    std::vector<SceneObject> boxes{};  // placed relative to this node
    std::vector<SceneNode> children{};
};

// Appends every box under `node` in world coordinates: its own first, then the children's, in order.
inline void flatten(const SceneNode& node, std::vector<SceneObject>& out, const glm::vec3& position = glm::vec3(0.0f),
                    const glm::quat& rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f)) {
    const glm::vec3 here = position + rotation * node.position;
    const glm::quat turned = rotation * node.rotation;
    for (SceneObject box : node.boxes) {
        box.position = here + turned * box.position;
        box.rotation = turned * box.rotation;
        out.push_back(box);
    }
    for (const SceneNode& child : node.children) flatten(child, out, here, turned);
}
