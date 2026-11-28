#pragma once
#include <string>
#include <vector>
#include "render/Shader.h"
#include "scene/SceneObject.h"

class SceneRenderer {
public:
    explicit SceneRenderer(const std::string& textureDir);  // throws if a picture is missing
    ~SceneRenderer();
    SceneRenderer(const SceneRenderer&) = delete;
    SceneRenderer& operator=(const SceneRenderer&) = delete;

    // The shader must be in use.
    // `hidden` objects starting at `hiddenFrom` are skipped: agents are drawn as avatars instead.
    // Solid objects only; call drawGlass() after them and after the avatars.
    void draw(const Shader& shader, const std::vector<SceneObject>& objects, size_t hiddenFrom = 0,
              size_t hidden = 0, bool normalMaps = false) const;
    // Transparent objects, farthest from the eye first, without writing depth.
    void drawGlass(const Shader& shader, const std::vector<SceneObject>& objects, const glm::vec3& eye) const;

private:
    void drawOne(const Shader& shader, const SceneObject& object, bool normalMaps) const;
    unsigned vao_ = 0;
    unsigned vbo_ = 0;
    unsigned textures_[static_cast<int>(Material::Count)] = {};  // 0: untextured
    unsigned normals_[static_cast<int>(Material::Count)] = {};   // 0: flat
};
