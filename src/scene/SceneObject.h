#pragma once
#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include "scene/Material.h"

// An instance of the unit cube, until real meshes are loaded.
struct SceneObject {
    std::string name;
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};  // identity
    glm::vec3 scale{1.0f};
    glm::vec3 color{1.0f};
    float specular = 0.1f;
    Material material = Material::Plain;  // with a texture, color tints it

    // Local to world: scale, then rotate, then translate.
    glm::mat4 model() const {
        return glm::translate(glm::mat4(1.0f), position) * glm::mat4_cast(rotation) *
               glm::scale(glm::mat4(1.0f), scale);
    }
};

inline SceneObject makeBox(const std::string& name, const glm::vec3& centre, const glm::vec3& size,
                           const glm::vec3& color, float specular = 0.1f, Material material = Material::Plain) {
    return {name, centre, glm::quat(1.0f, 0.0f, 0.0f, 0.0f), size, color, specular, material};
}
