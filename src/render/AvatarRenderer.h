#pragma once
#include <array>
#include <vector>

#include "animation/AvatarMesh.h"
#include "render/Shader.h"

// One vertex buffer per person; every agent reuses one of them with its own pose.
class AvatarRenderer {
public:
    explicit AvatarRenderer(const std::vector<SkinnedMesh>& people);
    ~AvatarRenderer();
    AvatarRenderer(const AvatarRenderer&) = delete;
    AvatarRenderer& operator=(const AvatarRenderer&) = delete;

    // The skinning shader must be in use.
    void draw(const Shader& shader, size_t person, const glm::mat4& model,
              const std::array<glm::mat4, kJoints>& bones, const glm::vec3& shirt) const;

private:
    struct Buffers {
        unsigned vao = 0, vbo = 0, ebo = 0;
        int count = 0;
    };
    std::vector<Buffers> people_;
};
