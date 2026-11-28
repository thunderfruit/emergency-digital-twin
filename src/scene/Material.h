#pragma once
#include <cmath>
#include <glm/glm.hpp>

// What a surface looks like. The order matches kMaterials.
enum class Material {
    Plain, Brick, Floor, Cream, Rough, Step, Riser, Door, Gate, Window, Board,
    SignFloor, SignExit, SignSafe, SignPool, SignExtinguisher, Glass, Count
};

struct MaterialInfo {
    const char* texture;  // PNG name under assets/textures; nullptr: only the object colour
    glm::vec2 tile;       // metres covered by one repetition; 0: stretched once over the face
    bool normalMap = false;    // <texture>_n.png tilts the normals
    bool transparent = false;  // the picture has an alpha channel and is drawn last
};

inline const MaterialInfo& materialInfo(Material material) {
    static const MaterialInfo kMaterials[static_cast<int>(Material::Count)] = {
        {nullptr, {0.0f, 0.0f}},
        {"brick", {3.0f, 1.8f}, true},  // sizes estimated from the photos
        {"floor", {2.0f, 2.0f}, true},
        {"cream", {2.0f, 0.95f}},
        {"rough", {1.0f, 1.0f}, true},
        {"step", {1.7f, 0.3f}, true},
        {"riser", {1.4f, 0.16f}},
        {"door", {0.0f, 0.0f}, true},
        {"gate", {0.0f, 0.0f}},
        {"window", {1.0f, 0.0f}},  // repeats sideways, fills the height
        {"board", {0.0f, 0.0f}},
        {"sign_floor", {0.0f, 0.0f}},
        {"sign_exit", {0.0f, 0.0f}},
        {"sign_safe", {0.0f, 0.0f}},
        {"sign_pool", {0.0f, 0.0f}},
        {"sign_extinguisher", {0.0f, 0.0f}},
        {"glass", {1.0f, 0.0f}, false, true},
    };
    return kMaterials[static_cast<int>(material)];
}

// Texture coordinates of a point of the unit cube, by planar projection on the face with that
// normal. u runs to the right and v up as seen from outside, so signs read correctly.
// basic.vert does the same computation: keep both in step.
inline glm::vec2 boxUv(const glm::vec3& local, const glm::vec3& normal, const glm::vec3& scale,
                       const glm::vec2& tile) {
    glm::vec3 right(1.0f, 0.0f, 0.0f), up(0.0f, 0.0f, -1.0f);  // top and bottom faces
    if (std::abs(normal.y) < 0.5f) {
        up = {0.0f, 1.0f, 0.0f};
        right = glm::cross(up, normal);
    }
    const glm::vec2 face(glm::dot(local, right), glm::dot(local, up));  // -0.5 to 0.5
    const glm::vec2 metres = face * glm::vec2(std::abs(glm::dot(scale, right)), std::abs(glm::dot(scale, up)));
    return {tile.x > 0.0f ? metres.x / tile.x : face.x + 0.5f, tile.y > 0.0f ? metres.y / tile.y : face.y + 0.5f};
}
