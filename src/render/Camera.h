#pragma once
#include <glm/glm.hpp>

struct CameraInput {
    glm::vec3 move{0.0f};  // x right, y up, z forward; each in [-1, 1]
    glm::vec2 look{0.0f};  // radians this frame: x yaw, y pitch
    float zoom = 0.0f;     // scroll steps, positive gets closer
};

// Base of every camera. Subclasses place the eye; the projection is shared.
class Camera {
public:
    bool orthographic = false;
    float fovDegrees = 60.0f;
    float nearPlane = 0.1f;
    float farPlane = 200.0f;

    virtual ~Camera() = default;
    virtual const char* name() const = 0;
    virtual glm::mat4 view() const = 0;
    virtual void update(double dt, const CameraInput& input) = 0;
    // Distance to what is being looked at; sizes the orthographic box.
    virtual float focusDistance() const { return 5.0f; }

    glm::mat4 projection(float aspect) const;
};
