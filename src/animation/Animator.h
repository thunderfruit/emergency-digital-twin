#pragma once
#include "animation/Skeleton.h"
#include "voice/Visemes.h"

enum class ClipId { Idle, Walk, Turn, React, Run };

const char* clipName(ClipId clip);
float clipSeconds(ClipId clip);
// Pose of a looping clip: the two keys around `time` are interpolated with slerp.
Pose sampleClip(ClipId clip, float time);
Pose blendPoses(const Pose& from, const Pose& to, float amount);  // 0: from, 1: to
// Moves the jaw and the corners of the mouth on top of whatever the body does.
void applyViseme(Pose& pose, Viseme viseme);

// Chooses the clip from what the agent is doing and cross-fades into it.
class Animator {
public:
    static constexpr float kFade = 0.2f;      // seconds
    static constexpr float kStride = 1.4f;    // metres per walk cycle, so feet do not slide
    static constexpr float kRunStride = 2.4f;
    static constexpr float kRunFrom = 1.9f;   // m/s: faster than anybody walks

    // speed in m/s, turnRate in rad/s.
    void update(float dt, float speed, float turnRate, bool reacting);
    ClipId clip() const { return clip_; }
    Pose pose() const;

private:
    ClipId clip_ = ClipId::Idle;
    float time_ = 0.0f;
    float fade_ = kFade;
    Pose from_;  // what was showing when the clip changed
};
