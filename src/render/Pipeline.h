#pragma once
#include <glm/glm.hpp>

// One point through every stage, as the vertex shader and the fixed stages do it.
struct PipelineTrace {
    glm::vec3 local;
    glm::vec4 world, view, clip;
    glm::vec3 ndc;      // clip.xyz / clip.w
    glm::vec3 window;   // pixels from the BOTTOM left; z is depth in [0, 1]
    bool insideClip;    // -w <= x, y, z <= w
};

inline PipelineTrace tracePoint(const glm::vec3& local, const glm::mat4& M, const glm::mat4& V,
                                const glm::mat4& P, int width, int height) {
    PipelineTrace t;
    t.local = local;
    t.world = M * glm::vec4(local, 1.0f);
    t.view = V * t.world;
    t.clip = P * t.view;
    const float w = t.clip.w;
    t.insideClip = w > 0.0f && std::abs(t.clip.x) <= w && std::abs(t.clip.y) <= w && std::abs(t.clip.z) <= w;
    t.ndc = w != 0.0f ? glm::vec3(t.clip) / w : glm::vec3(0.0f);
    t.window = {(t.ndc.x + 1.0f) * 0.5f * width, (t.ndc.y + 1.0f) * 0.5f * height, (t.ndc.z + 1.0f) * 0.5f};
    return t;
}
