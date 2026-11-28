#include "render/LineRenderer.h"

#include <cstddef>
#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>

LineRenderer::LineRenderer(const std::string& vertexPath, const std::string& fragmentPath)
    : shader_(vertexPath, fragmentPath) {
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(LineVertex), nullptr);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(LineVertex),
                          reinterpret_cast<void*>(offsetof(LineVertex, color)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
}

LineRenderer::~LineRenderer() {
    glDeleteBuffers(1, &vbo_);
    glDeleteVertexArrays(1, &vao_);
}

void LineRenderer::draw(const std::vector<LineVertex>& lines, const glm::mat4& viewProjection) const {
    if (lines.empty()) return;
    shader_.use();
    glUniformMatrix4fv(glGetUniformLocation(shader_.id(), "viewProjection"), 1, GL_FALSE,
                       glm::value_ptr(viewProjection));
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, lines.size() * sizeof(LineVertex), lines.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(lines.size()));
}
