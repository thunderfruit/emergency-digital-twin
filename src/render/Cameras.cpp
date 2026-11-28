#include "render/Cameras.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace {

constexpr float kSpeed = 3.0f;       // metres per second
constexpr float kMaxPitch = 1.55f;   // just under 90 degrees: lookAt breaks when parallel to up
const glm::vec3 kUp{0.0f, 1.0f, 0.0f};

glm::vec3 forwardFrom(float yaw, float pitch) {
    return {std::cos(pitch) * std::sin(yaw), std::sin(pitch), -std::cos(pitch) * std::cos(yaw)};
}

}  // namespace

glm::mat4 Camera::projection(float aspect) const {
    const float halfFov = glm::radians(fovDegrees) * 0.5f;
    if (!orthographic) return glm::perspective(2.0f * halfFov, aspect, nearPlane, farPlane);
    // Same height as the perspective frustum at the focus distance, so toggling keeps the framing.
    const float h = focusDistance() * std::tan(halfFov);
    return glm::ortho(-h * aspect, h * aspect, -h, h, nearPlane, farPlane);
}

glm::mat4 FreeCamera::view() const {
    return glm::lookAt(position_, position_ + forwardFrom(yaw_, pitch_), kUp);
}

void FreeCamera::update(double dt, const CameraInput& input) {
    yaw_ += input.look.x;
    pitch_ = std::clamp(pitch_ + input.look.y, -kMaxPitch, kMaxPitch);
    const glm::vec3 forward = forwardFrom(yaw_, pitch_);
    const glm::vec3 right = glm::normalize(glm::cross(forward, kUp));
    const float step = kSpeed * static_cast<float>(dt);
    position_ += (right * input.move.x + kUp * input.move.y + forward * input.move.z) * step;
    position_.y = std::max(position_.y, kLowestEye);
}

glm::mat4 OrbitCamera::view() const {
    glm::vec3 eye = target_ - forwardFrom(yaw_, pitch_) * distance_;
    eye.y = std::max(eye.y, kLowestEye);
    return glm::lookAt(eye, target_, kUp);
}

void OrbitCamera::update(double, const CameraInput& input) {
    yaw_ += input.look.x;
    pitch_ = std::clamp(pitch_ + input.look.y, -kMaxPitch, kMaxPitch);
    distance_ = std::clamp(distance_ * std::pow(0.9f, input.zoom), minDistance_, maxDistance_);
}

glm::mat4 TopDownCamera::view() const {
    return glm::lookAt(target_ + kUp * height_, target_, glm::vec3(0.0f, 0.0f, -1.0f));
}

void TopDownCamera::update(double dt, const CameraInput& input) {
    const float step = 2.0f * kSpeed * static_cast<float>(dt);
    target_ += glm::vec3(input.move.x, 0.0f, -input.move.z) * step;
    height_ = std::clamp(height_ * std::pow(0.9f, input.zoom), 3.0f, 120.0f);
}
