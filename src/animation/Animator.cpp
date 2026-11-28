#include "animation/Animator.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>

namespace {

// Degrees around X (swing forwards is negative), Y (twist) and Z (away from the body).
struct Turn3 {
    Joint joint;
    float x, y, z;
};

struct Key {
    float time;
    Pose pose;
};

Pose key(std::initializer_list<Turn3> turns, float bob = 0.0f) {
    Pose pose;
    // Arms hang slightly away from the body in every clip.
    pose.rotation[ArmL] = glm::angleAxis(glm::radians(6.0f), glm::vec3(0, 0, 1));
    pose.rotation[ArmR] = glm::angleAxis(glm::radians(-6.0f), glm::vec3(0, 0, 1));
    for (const Turn3& t : turns)
        pose.rotation[t.joint] = glm::quat(glm::radians(glm::vec3(t.x, t.y, t.z)));
    pose.shift[Hips].y = bob;
    return pose;
}

// The last key of each clip equals the first, so it loops without a jump.
std::vector<Key> makeIdle() {
    const Pose rest = key({{ForearmL, -8, 0, 0}, {ForearmR, -8, 0, 0}});
    const Pose breathe = key({{ForearmL, -12, 0, 0}, {ForearmR, -12, 0, 0}, {Chest, -3, 0, 0}, {Head, 2, 8, 0}}, 0.006f);
    return {{0.0f, rest}, {1.0f, breathe}, {2.0f, rest}};
}

std::vector<Key> makeWalk() {
    // Contact, passing, opposite contact, opposite passing.
    const Pose left = key({{ThighL, -30, 0, 0}, {ShinL, 8, 0, 0}, {ThighR, 22, 0, 0}, {ShinR, 20, 0, 0},
                           {ArmL, 22, 0, 6}, {ArmR, -22, 0, -6}, {ForearmL, -15, 0, 0}, {ForearmR, -30, 0, 0},
                           {Spine, 3, 6, 0}}, -0.025f);
    const Pose passLeft = key({{ThighL, -4, 0, 0}, {ShinL, 4, 0, 0}, {ThighR, -12, 0, 0}, {ShinR, 60, 0, 0},
                               {ForearmL, -20, 0, 0}, {ForearmR, -20, 0, 0}, {Spine, 3, 0, 0}}, 0.01f);
    const Pose right = key({{ThighR, -30, 0, 0}, {ShinR, 8, 0, 0}, {ThighL, 22, 0, 0}, {ShinL, 20, 0, 0},
                            {ArmR, 22, 0, -6}, {ArmL, -22, 0, 6}, {ForearmR, -15, 0, 0}, {ForearmL, -30, 0, 0},
                            {Spine, 3, -6, 0}}, -0.025f);
    const Pose passRight = key({{ThighR, -4, 0, 0}, {ShinR, 4, 0, 0}, {ThighL, -12, 0, 0}, {ShinL, 60, 0, 0},
                                {ForearmL, -20, 0, 0}, {ForearmR, -20, 0, 0}, {Spine, 3, 0, 0}}, 0.01f);
    return {{0.0f, left}, {0.25f, passLeft}, {0.5f, right}, {0.75f, passRight}, {1.0f, left}};
}

std::vector<Key> makeTurn() {
    const Pose rest = key({{ForearmL, -15, 0, 0}, {ForearmR, -15, 0, 0}});
    const Pose stepL = key({{ThighL, -18, 15, 0}, {ShinL, 35, 0, 0}, {Spine, 0, 12, 0}, {Head, 0, 22, 0},
                            {ForearmL, -25, 0, 0}, {ForearmR, -15, 0, 0}});
    const Pose stepR = key({{ThighR, -18, 15, 0}, {ShinR, 35, 0, 0}, {Spine, 0, 6, 0}, {Head, 0, 10, 0},
                            {ForearmL, -15, 0, 0}, {ForearmR, -25, 0, 0}});
    return {{0.0f, rest}, {0.35f, stepL}, {0.7f, stepR}, {1.0f, rest}};
}

std::vector<Key> makeReact() {
    const Pose rest = key({});
    const Pose startle = key({{ArmL, -60, 0, 35}, {ArmR, -60, 0, -35}, {ForearmL, -95, 0, 0}, {ForearmR, -95, 0, 0},
                              {Spine, -10, 0, 0}, {Head, -8, 0, 0}, {ThighL, -12, 0, 0}, {ShinL, 25, 0, 0},
                              {ThighR, -12, 0, 0}, {ShinR, 25, 0, 0}}, -0.05f);
    const Pose look = key({{ArmL, -40, 0, 30}, {ArmR, -40, 0, -30}, {ForearmL, -80, 0, 0}, {ForearmR, -80, 0, 0},
                           {Head, 0, 40, 0}, {Chest, 0, 15, 0}});
    return {{0.0f, rest}, {0.35f, startle}, {0.9f, look}, {1.5f, rest}};
}

std::vector<Key> makeRun() {
    // Longer reach, bent elbows pumping and the trunk leaning into it.
    const Pose left = key({{ThighL, -55, 0, 0}, {ShinL, 30, 0, 0}, {ThighR, 30, 0, 0}, {ShinR, 55, 0, 0},
                           {ArmL, 45, 0, 8}, {ArmR, -45, 0, -8}, {ForearmL, -85, 0, 0}, {ForearmR, -95, 0, 0},
                           {Spine, 12, 8, 0}, {Chest, 4, 0, 0}}, -0.03f);
    const Pose flyLeft = key({{ThighL, -10, 0, 0}, {ShinL, 25, 0, 0}, {ThighR, -25, 0, 0}, {ShinR, 105, 0, 0},
                              {ForearmL, -90, 0, 0}, {ForearmR, -90, 0, 0}, {Spine, 12, 0, 0}, {Chest, 4, 0, 0}}, 0.05f);
    const Pose right = key({{ThighR, -55, 0, 0}, {ShinR, 30, 0, 0}, {ThighL, 30, 0, 0}, {ShinL, 55, 0, 0},
                            {ArmR, 45, 0, -8}, {ArmL, -45, 0, 8}, {ForearmR, -85, 0, 0}, {ForearmL, -95, 0, 0},
                            {Spine, 12, -8, 0}, {Chest, 4, 0, 0}}, -0.03f);
    const Pose flyRight = key({{ThighR, -10, 0, 0}, {ShinR, 25, 0, 0}, {ThighL, -25, 0, 0}, {ShinL, 105, 0, 0},
                               {ForearmL, -90, 0, 0}, {ForearmR, -90, 0, 0}, {Spine, 12, 0, 0}, {Chest, 4, 0, 0}}, 0.05f);
    return {{0.0f, left}, {0.18f, flyLeft}, {0.36f, right}, {0.54f, flyRight}, {0.72f, left}};
}

const std::vector<Key>& keysOf(ClipId clip) {
    static const std::vector<Key> kClips[] = {makeIdle(), makeWalk(), makeTurn(), makeReact(), makeRun()};
    return kClips[static_cast<int>(clip)];
}

}  // namespace

const char* clipName(ClipId clip) {
    const char* names[] = {"reposo", "desplazamiento", "giro", "reaccion", "carrera"};
    return names[static_cast<int>(clip)];
}

float clipSeconds(ClipId clip) { return keysOf(clip).back().time; }

Pose blendPoses(const Pose& from, const Pose& to, float amount) {
    Pose out;
    for (int i = 0; i < kJoints; ++i) {
        out.rotation[i] = glm::slerp(from.rotation[i], to.rotation[i], amount);
        out.shift[i] = glm::mix(from.shift[i], to.shift[i], amount);
    }
    return out;
}

Pose sampleClip(ClipId clip, float time) {
    const auto& keys = keysOf(clip);
    const float t = std::fmod(std::max(time, 0.0f), keys.back().time);
    size_t next = 1;
    while (next + 1 < keys.size() && keys[next].time <= t) ++next;
    const Key &a = keys[next - 1], &b = keys[next];
    return blendPoses(a.pose, b.pose, (t - a.time) / (b.time - a.time));
}

void applyViseme(Pose& pose, Viseme viseme) {
    // Jaw opening (radians), extra half-width and forward push of the corners (metres).
    struct Shape {
        float jaw, wide, forward;
    };
    static const Shape kShapes[] = {
        {0.02f, 0.0f, 0.0f},       // rest
        {0.32f, 0.0f, 0.0f},       // A
        {0.13f, 0.009f, 0.0f},     // E, I
        {0.24f, -0.010f, 0.006f},  // O
        {0.11f, -0.016f, 0.011f},  // U
        {0.0f, -0.002f, 0.0f},     // M, B, P
        {0.05f, 0.003f, -0.003f},  // F, V
        {0.17f, 0.003f, 0.0f},     // other consonants
    };
    const Shape& shape = kShapes[static_cast<int>(viseme)];
    pose.rotation[Jaw] = glm::angleAxis(shape.jaw, glm::vec3(1, 0, 0));
    pose.shift[LipL] = {shape.wide, -shape.jaw * 0.02f, shape.forward};
    pose.shift[LipR] = {-shape.wide, -shape.jaw * 0.02f, shape.forward};
}

void Animator::update(float dt, float speed, float turnRate, bool reacting) {
    const ClipId wanted = reacting            ? ClipId::React
                          : speed > kRunFrom  ? ClipId::Run
                          : speed > 0.15f     ? ClipId::Walk
                          : std::abs(turnRate) > 0.8f ? ClipId::Turn
                                                      : ClipId::Idle;
    if (wanted != clip_) {
        from_ = pose();
        clip_ = wanted;
        time_ = 0.0f;
        fade_ = 0.0f;
    }
    // The walk advances with the distance covered, the others with time.
    const float stride = clip_ == ClipId::Walk ? kStride : clip_ == ClipId::Run ? kRunStride : 0.0f;
    time_ += stride > 0.0f ? dt * speed / stride * clipSeconds(clip_) : dt;
    fade_ = std::min(fade_ + dt, kFade);
}

Pose Animator::pose() const {
    const Pose now = sampleClip(clip_, time_);
    return fade_ >= kFade ? now : blendPoses(from_, now, fade_ / kFade);
}
