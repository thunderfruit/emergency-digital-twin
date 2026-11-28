#pragma once
#include <string>
#include <vector>
#include <glm/glm.hpp>

#include "render/DebugGeometry.h"
#include "render/Shader.h"

class LineRenderer {
public:
    LineRenderer(const std::string& vertexPath, const std::string& fragmentPath);
    ~LineRenderer();
    LineRenderer(const LineRenderer&) = delete;
    LineRenderer& operator=(const LineRenderer&) = delete;

    void draw(const std::vector<LineVertex>& lines, const glm::mat4& viewProjection) const;

private:
    Shader shader_;
    unsigned vao_ = 0;
    unsigned vbo_ = 0;
};
