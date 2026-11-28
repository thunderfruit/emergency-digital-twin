#pragma once
#include <vector>
#include <glm/glm.hpp>

// Plain data: it is copied to shader uniforms as is.
struct Light {
    static constexpr size_t kMax = 24;  // must match MAX_LIGHTS in basic.frag

    enum class Type { Directional, Point, Spot };
    enum class Group { Sun, Main, Emergency };  // what is switched together

    Type type = Type::Point;
    Group group = Group::Main;
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f, -1.0f, 0.0f};  // where the light travels, unit length
    glm::vec3 color{1.0f};
    glm::vec3 attenuation{1.0f, 0.09f, 0.032f};  // constant, linear, quadratic
    float innerCutoffDegrees = 25.0f;
    float outerCutoffDegrees = 40.0f;
    bool enabled = true;
};

inline void setGroup(std::vector<Light>& lights, Light::Group group, bool enabled) {
    for (auto& light : lights)
        if (light.group == group) light.enabled = enabled;
}

// If any of the group is on, turns it off; otherwise turns it on.
inline void toggleGroup(std::vector<Light>& lights, Light::Group group) {
    bool anyOn = false;
    for (const auto& light : lights) anyOn = anyOn || (light.group == group && light.enabled);
    setGroup(lights, group, !anyOn);
}
