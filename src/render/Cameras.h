#pragma once
#include "render/Camera.h"

constexpr float kLowestEye = 0.3f;  // metres: no camera goes through the floor

// Walks around freely. yaw = pitch = 0 looks towards -Z.
class FreeCamera : public Camera {
public:
    explicit FreeCamera(const glm::vec3& position = {0.0f, 1.6f, 5.0f}, float yaw = 0.0f)
        : position_(position), yaw_(yaw) {}
    const char* name() const override { return "libre"; }
    glm::mat4 view() const override;
    void update(double dt, const CameraInput& input) override;
    const glm::vec3& position() const { return position_; }
    void setPosition(const glm::vec3& position) { position_ = position; }
    float pitch() const { return pitch_; }

private:
    glm::vec3 position_;
    float yaw_;
    float pitch_ = 0.0f;
};

// Turns around a fixed point.
class OrbitCamera : public Camera {
public:
    OrbitCamera(const glm::vec3& target = {0.0f, 1.0f, 0.0f}, float distance = 12.0f)
        : target_(target), distance_(distance) {}
    const char* name() const override { return "orbital"; }
    glm::mat4 view() const override;
    void update(double dt, const CameraInput& input) override;
    float focusDistance() const override { return distance_; }
    void setTarget(const glm::vec3& target) { target_ = target; }

protected:
    glm::vec3 target_;
    float distance_;
    float yaw_ = 0.0f;
    float pitch_ = -0.5f;
    float minDistance_ = 1.0f;
    float maxDistance_ = 90.0f;
};

// Orbit whose target is moved every frame by whoever is being followed.
class FollowCamera : public OrbitCamera {
public:
    FollowCamera() : OrbitCamera({0.0f, 1.0f, 0.0f}, 4.0f) {}
    const char* name() const override { return "seguimiento"; }
};

// Close orbit for looking at one object or vertex.
class InspectCamera : public OrbitCamera {
public:
    explicit InspectCamera(const glm::vec3& target = {0.0f, 0.5f, 0.0f}) : OrbitCamera(target, 2.0f) {
        minDistance_ = 0.2f;
        maxDistance_ = 5.0f;
        nearPlane = 0.01f;
    }
    const char* name() const override { return "inspeccion"; }
};

// Looks straight down; -Z is up on screen.
class TopDownCamera : public Camera {
public:
    TopDownCamera(const glm::vec3& target = {0.0f, 0.0f, 0.0f}, float height = 20.0f)
        : target_(target), height_(height) {}
    const char* name() const override { return "cenital"; }
    glm::mat4 view() const override;
    void update(double dt, const CameraInput& input) override;
    float focusDistance() const override { return height_; }

private:
    glm::vec3 target_;
    float height_;
};
