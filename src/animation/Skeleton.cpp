#include "animation/Skeleton.h"

#include <glm/gtc/matrix_transform.hpp>

const std::array<JointInfo, kJoints>& joints() {
    static const std::array<JointInfo, kJoints> kList = {{
        {"hips", -1, {0.0f, 0.95f, 0.0f}},      {"spine", Hips, {0.0f, 0.12f, 0.0f}},
        {"chest", Spine, {0.0f, 0.18f, 0.0f}},  {"neck", Chest, {0.0f, 0.22f, 0.0f}},
        {"head", Neck, {0.0f, 0.08f, 0.0f}},    {"jaw", Head, {0.0f, 0.065f, 0.01f}},
        {"lip_l", Head, {0.032f, 0.045f, 0.096f}}, {"lip_r", Head, {-0.032f, 0.045f, 0.096f}},
        {"clavicle_l", Chest, {0.05f, 0.17f, 0.0f}},  {"arm_l", ClavicleL, {0.13f, 0.0f, 0.0f}},
        {"forearm_l", ArmL, {0.0f, -0.28f, 0.0f}},    {"hand_l", ForearmL, {0.0f, -0.26f, 0.0f}},
        {"clavicle_r", Chest, {-0.05f, 0.17f, 0.0f}}, {"arm_r", ClavicleR, {-0.13f, 0.0f, 0.0f}},
        {"forearm_r", ArmR, {0.0f, -0.28f, 0.0f}},    {"hand_r", ForearmR, {0.0f, -0.26f, 0.0f}},
        {"thigh_l", Hips, {0.09f, -0.03f, 0.0f}},     {"shin_l", ThighL, {0.0f, -0.43f, 0.0f}},
        {"foot_l", ShinL, {0.0f, -0.43f, 0.0f}},      {"toe_l", FootL, {0.0f, -0.05f, 0.12f}},
        {"thigh_r", Hips, {-0.09f, -0.03f, 0.0f}},    {"shin_r", ThighR, {0.0f, -0.43f, 0.0f}},
        {"foot_r", ShinR, {0.0f, -0.43f, 0.0f}},      {"toe_r", FootR, {0.0f, -0.05f, 0.12f}},
    }};
    return kList;
}

Offsets restOffsets() {
    Offsets offsets;
    for (int i = 0; i < kJoints; ++i) offsets[i] = joints()[i].offset;
    return offsets;
}

std::array<glm::mat4, kJoints> globalTransforms(const Pose& pose, const Offsets& offsets) {
    std::array<glm::mat4, kJoints> global;
    for (int i = 0; i < kJoints; ++i) {
        const JointInfo& joint = joints()[i];
        const glm::mat4 local = glm::translate(glm::mat4(1.0f), offsets[i] + pose.shift[i]) *
                                glm::mat4_cast(pose.rotation[i]);
        global[i] = joint.parent < 0 ? local : global[joint.parent] * local;
    }
    return global;
}

glm::vec3 restPosition(Joint joint) {
    glm::vec3 position(0.0f);
    for (int i = joint; i >= 0; i = joints()[i].parent) position += joints()[i].offset;
    return position;
}

std::array<glm::mat4, kJoints> skinMatrices(const Pose& pose, const Offsets& offsets) {
    auto matrices = globalTransforms(pose, offsets);
    // Rest rotations are identities, so the inverse bind matrix is just the opposite translation.
    std::array<glm::vec3, kJoints> rest;
    for (int i = 0; i < kJoints; ++i) {
        const int parent = joints()[i].parent;
        rest[i] = parent < 0 ? offsets[i] : rest[parent] + offsets[i];
        matrices[i] = matrices[i] * glm::translate(glm::mat4(1.0f), -rest[i]);
    }
    return matrices;
}
