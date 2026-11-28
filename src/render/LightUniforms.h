#pragma once
#include <vector>
#include "render/Shader.h"
#include "scene/Light.h"

// Copies the lights that are on into the shader. The shader must be in use.
void uploadLights(const Shader& shader, const std::vector<Light>& lights);
