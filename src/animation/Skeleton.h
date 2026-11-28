#pragma once
#include <array>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

// Parents always come before their children. The avatar faces +Z, so its left is +X.
enum Joint {
    Hips, Spine, Chest, Neck, Head, Jaw, LipL, LipR,
    ClavicleL, ArmL, ForearmL, HandL, ClavicleR, ArmR, ForearmR, HandR,
    ThighL, ShinL, FootL, ToeL, ThighR, ShinR, FootR, ToeR,
    kJoints
};

struct JointInfo {
    const char* name;
    int parent;        // -1: root
    glm::vec3 offset;  // from the parent in the rest pose, metres
};

const std::array<JointInfo, kJoints>& joints();

using Offsets = std::array<glm::vec3, kJoints>;  // of each joint from its parent, at rest
Offsets restOffsets();                           // the standard ones

// How each joint differs from the rest pose. Default constructed: rest pose.
struct Pose {
    std::array<glm::quat, kJoints> rotation;
    std::array<glm::vec3, kJoints> shift;  // added to the joint's offset
    Pose() {
        rotation.fill(glm::quat(1.0f, 0.0f, 0.0f, 0.0f));
        shift.fill(glm::vec3(0.0f));
    }
};

// Joint to model space: parent's global times the joint's local transform.
std::array<glm::mat4, kJoints> globalTransforms(const Pose& pose, const Offsets& offsets = restOffsets());
// Rest-pose vertex to posed vertex: global times the inverse of the global rest transform.
std::array<glm::mat4, kJoints> skinMatrices(const Pose& pose, const Offsets& offsets = restOffsets());
glm::vec3 restPosition(Joint joint);
