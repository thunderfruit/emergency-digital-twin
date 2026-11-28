#include <cmath>
#include <cstdlib>
#include <iostream>

#include "animation/Animator.h"
#include "animation/AvatarMesh.h"
#include "simulation/Simulation.h"
#include "simulation/States.h"

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

static glm::vec3 jointAt(const Pose& pose, Joint joint) {
    return glm::vec3(globalTransforms(pose)[joint][3]);
}

// Lowest point of the lower lip after skinning, in the head's rest position.
static float lowerLip(const SkinnedMesh& mesh, const Pose& pose) {
    const auto bones = skinMatrices(pose);
    float low = 10.0f;
    for (const auto& v : mesh.vertices)
        if (v.joints[0] == Jaw) low = std::min(low, skinPosition(v, bones).y);
    return low;
}

static float mouthWidth(const Pose& pose) { return jointAt(pose, LipL).x - jointAt(pose, LipR).x; }

int main() {
    CHECK(kJoints >= 20);
    for (int i = 1; i < kJoints; ++i) CHECK(joints()[i].parent >= 0 && joints()[i].parent < i);

    // At rest nothing moves: global times inverse bind is the identity.
    for (const auto& m : skinMatrices(Pose{}))
        for (int c = 0; c < 4; ++c) CHECK(glm::length(m[c] - glm::mat4(1.0f)[c]) < 1e-5f);

    // Rotating a shoulder carries its hand and nothing else.
    Pose raised;
    raised.rotation[ArmL] = glm::angleAxis(1.5f, glm::vec3(0, 0, 1));
    CHECK(jointAt(raised, HandL).y > jointAt(Pose{}, HandL).y + 0.3f);
    CHECK(glm::length(jointAt(raised, HandR) - jointAt(Pose{}, HandR)) < 1e-5f);
    CHECK(glm::length(jointAt(raised, FootL) - jointAt(Pose{}, FootL)) < 1e-5f);

    const SkinnedMesh mesh = buildAvatar(0);
    CHECK(mesh.indices.size() % 3 == 0 && !mesh.indices.empty());
    for (unsigned index : mesh.indices) CHECK(index < mesh.vertices.size());
    bool blended = false;
    for (const auto& v : mesh.vertices) {
        CHECK(std::abs(v.weights[0] + v.weights[1] - 1.0f) < 1e-5f);
        CHECK(v.joints[0] < kJoints && v.joints[1] < kJoints);
        blended = blended || (v.weights[1] > 0.2f);
    }
    CHECK(blended);  // smooth skinning, not rigid pieces
    const SkinnedMesh other = buildAvatar(1);  // another person: different skin or hair
    bool differs = other.vertices.size() != mesh.vertices.size();
    for (size_t i = 0; !differs && i < mesh.vertices.size(); ++i) differs = other.vertices[i].color != mesh.vertices[i].color;
    CHECK(differs);

    // Keys are interpolated and the clip repeats.
    const Pose a = sampleClip(ClipId::Walk, 0.0f), b = sampleClip(ClipId::Walk, 0.25f);
    const Pose half = sampleClip(ClipId::Walk, 0.125f), again = sampleClip(ClipId::Walk, 1.0f);
    const float angleA = jointAt(a, FootL).z, angleB = jointAt(b, FootL).z, angleHalf = jointAt(half, FootL).z;
    CHECK(angleHalf > std::min(angleA, angleB) - 0.05f && angleHalf < std::max(angleA, angleB) + 0.05f);
    CHECK(glm::length(jointAt(again, FootL) - jointAt(a, FootL)) < 1e-4f);
    CHECK(glm::length(jointAt(sampleClip(ClipId::Walk, 0.0f), FootL) - jointAt(sampleClip(ClipId::Walk, 0.5f), FootL)) > 0.2f);
    for (ClipId clip : {ClipId::Idle, ClipId::Turn, ClipId::React}) {
        float moved = 0.0f;
        for (int j = 0; j < kJoints; ++j)
            moved += glm::length(jointAt(sampleClip(clip, 0.0f), static_cast<Joint>(j)) -
                                 jointAt(sampleClip(clip, 0.35f), static_cast<Joint>(j)));
        CHECK(moved > 0.005f);
    }
    CHECK(glm::length(jointAt(blendPoses(a, raised, 0.0f), HandL) - jointAt(a, HandL)) < 1e-4f);
    CHECK(glm::length(jointAt(blendPoses(a, raised, 1.0f), HandL) - jointAt(raised, HandL)) < 1e-4f);

    // Mouth shapes: A opens, U is narrow, E/I is wide, and at least six differ.
    const auto mouth = [](Viseme v) {
        Pose pose;
        applyViseme(pose, v);
        return pose;
    };
    CHECK(lowerLip(mesh, mouth(Viseme::A)) < lowerLip(mesh, mouth(Viseme::Rest)) - 0.01f);
    CHECK(mouthWidth(mouth(Viseme::U)) < mouthWidth(mouth(Viseme::Rest)) - 0.01f);
    CHECK(mouthWidth(mouth(Viseme::EI)) > mouthWidth(mouth(Viseme::Rest)) + 0.01f);

    // The animator picks the clip from what the agent is doing.
    Animator animator;
    animator.update(0.5f, 0.0f, 0.0f, false);
    CHECK(animator.clip() == ClipId::Idle);
    animator.update(0.5f, 1.2f, 0.0f, false);
    CHECK(animator.clip() == ClipId::Walk);
    animator.update(0.5f, 2.8f, 0.0f, false);
    CHECK(animator.clip() == ClipId::Run);
    CHECK(glm::length(jointAt(sampleClip(ClipId::Run, 0.0f), FootL) - jointAt(sampleClip(ClipId::Run, 0.3f), FootL)) > 0.4f);
    animator.update(0.5f, 0.0f, 3.0f, false);
    CHECK(animator.clip() == ClipId::Turn);
    animator.update(0.5f, 0.0f, 0.0f, true);
    CHECK(animator.clip() == ClipId::React);

    // Manual control: forward moves along the heading, steering turns; walls still stop it.
    const Floor3 floor = makeFloor3();
    Simulation simulation(floor);
    Params params;
    params.agents = 1;
    simulation.start(ScenarioKind::None, params);
    Agent& agent = simulation.world().agents[0];
    giveState(simulation.world(), 0, std::make_unique<ManualState>());
    agent.position = {floor.centre.x, 0.0f, floor.centre.z};
    agent.heading = 1.5708f;  // facing +X
    agent.drive = {0.0f, 1.0f};
    for (int i = 0; i < 120; ++i) simulation.step(1.0 / 60.0);
    CHECK(agent.position.x > floor.centre.x + 1.0f && std::abs(agent.position.z - floor.centre.z) < 0.2f);
    agent.drive = {1.0f, 0.0f};
    for (int i = 0; i < 30; ++i) simulation.step(1.0 / 60.0);
    CHECK(std::abs(agent.heading - 1.5708f) > 0.5f);
    agent.drive = {0.0f, 1.0f};
    agent.heading = 0.0f;  // facing +Z, into the south side
    for (int i = 0; i < 600; ++i) simulation.step(1.0 / 60.0);
    CHECK(agent.position.z < floor.centre.z + 4.0f);
}
