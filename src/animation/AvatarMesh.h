#pragma once
#include <array>
#include <vector>
#include <glm/glm.hpp>

#include "animation/Skeleton.h"

struct SkinVertex {
    glm::vec3 position;  // rest pose, metres
    glm::vec3 normal;
    glm::vec3 color;
    float tint;          // 1: the shirt, painted with the colour of the agent's state
    std::array<int, 2> joints;
    std::array<float, 2> weights;  // add up to 1
};

struct SkinnedMesh {
    std::vector<SkinVertex> vertices;
    std::vector<unsigned> indices;  // counter-clockwise from outside
    Offsets offsets = restOffsets();  // each person may have their own proportions
};

constexpr int kAvatarCount = 4;

// Placeholder people made by code until the four members are scanned. variant: 0 to 3.
SkinnedMesh buildAvatar(int variant);

// Linear blend skinning of one vertex, as skin.vert does it.
inline glm::vec3 skinPosition(const SkinVertex& v, const std::array<glm::mat4, kJoints>& bones) {
    const glm::mat4 blend = bones[v.joints[0]] * v.weights[0] + bones[v.joints[1]] * v.weights[1];
    return glm::vec3(blend * glm::vec4(v.position, 1.0f));
}
