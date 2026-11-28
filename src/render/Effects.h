#pragma once
#include <glm/glm.hpp>

#include "render/Shader.h"

// What can be switched on and off, to compare with and without.
struct EffectSettings {
    bool shadows = true;
    bool normalMaps = true;
    bool ssao = true;
    bool particles = true;  // fire and smoke
    bool roofs = true;
};

// Depth of the scene seen from the sun.
class ShadowMap {
public:
    static constexpr int kSize = 4096;
    ShadowMap();
    ~ShadowMap();
    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;

    // Orthographic camera along `sunDirection` that covers the box from `low` to `high`.
    static glm::mat4 sunView(const glm::vec3& sunDirection, const glm::vec3& low, const glm::vec3& high);
    static glm::mat4 sunProjection(const glm::vec3& low, const glm::vec3& high);

    void begin() const;  // bind and clear; draw the casters, then go back to your framebuffer
    void bind(int textureUnit) const;

private:
    unsigned frame_ = 0, depth_ = 0;
};

// The scene goes to textures so occlusion can be computed from its depth afterwards.
class AmbientOcclusion {
public:
    explicit AmbientOcclusion(const char* shaderDirectory);
    ~AmbientOcclusion();
    AmbientOcclusion(const AmbientOcclusion&) = delete;
    AmbientOcclusion& operator=(const AmbientOcclusion&) = delete;

    void begin(int width, int height);  // draw the scene after this
    // Computes the occlusion and writes the darkened scene, with its depth, to the screen.
    void end(const glm::mat4& projection);

private:
    void resize(int width, int height);
    Shader occlude_, composite_;
    unsigned vao_ = 0, scene_ = 0, color_ = 0, depth_ = 0, half_ = 0, occlusion_ = 0;
    int width_ = 0, height_ = 0;
};

class FireParticles {
public:
    explicit FireParticles(const char* shaderDirectory);
    ~FireParticles();
    FireParticles(const FireParticles&) = delete;
    FireParticles& operator=(const FireParticles&) = delete;

    // Transparent: call after everything solid. `light`: 1 by day, less in the dark.
    void draw(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& centre, float radius, float time,
              float light) const;

private:
    Shader shader_;
    unsigned vao_ = 0;
};
