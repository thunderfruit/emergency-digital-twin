#include "render/LightUniforms.h"

#include <cmath>
#include <stdexcept>
#include <string>

#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>

void uploadLights(const Shader& shader, const std::vector<Light>& lights) {
    if (lights.size() > Light::kMax) throw std::runtime_error("Demasiadas luces para el shader");
    int count = 0;
    for (const auto& light : lights) {
        if (!light.enabled) continue;
        const std::string prefix = "lights[" + std::to_string(count++) + "].";
        const auto at = [&](const char* field) { return glGetUniformLocation(shader.id(), (prefix + field).c_str()); };
        glUniform1i(at("type"), static_cast<int>(light.type));
        glUniform3fv(at("position"), 1, glm::value_ptr(light.position));
        glUniform3fv(at("direction"), 1, glm::value_ptr(light.direction));
        glUniform3fv(at("color"), 1, glm::value_ptr(light.color));
        glUniform3fv(at("attenuation"), 1, glm::value_ptr(light.attenuation));
        glUniform1f(at("innerCos"), std::cos(glm::radians(light.innerCutoffDegrees)));
        glUniform1f(at("outerCos"), std::cos(glm::radians(light.outerCutoffDegrees)));
    }
    glUniform1i(glGetUniformLocation(shader.id(), "lightCount"), count);
}
