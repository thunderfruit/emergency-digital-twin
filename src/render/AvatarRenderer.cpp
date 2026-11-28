#include "render/AvatarRenderer.h"

#include <cstddef>
#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>

AvatarRenderer::AvatarRenderer(const std::vector<SkinnedMesh>& people) {
    for (const auto& mesh : people) {
        Buffers b;
        glGenVertexArrays(1, &b.vao);
        glGenBuffers(1, &b.vbo);
        glGenBuffers(1, &b.ebo);
        glBindVertexArray(b.vao);
        glBindBuffer(GL_ARRAY_BUFFER, b.vbo);
        glBufferData(GL_ARRAY_BUFFER, mesh.vertices.size() * sizeof(SkinVertex), mesh.vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh.indices.size() * sizeof(unsigned), mesh.indices.data(),
                     GL_STATIC_DRAW);
        const auto attribute = [](unsigned location, int size, size_t offset) {
            glVertexAttribPointer(location, size, GL_FLOAT, GL_FALSE, sizeof(SkinVertex),
                                  reinterpret_cast<void*>(offset));
            glEnableVertexAttribArray(location);
        };
        attribute(0, 3, offsetof(SkinVertex, position));
        attribute(1, 3, offsetof(SkinVertex, normal));
        attribute(2, 3, offsetof(SkinVertex, color));
        attribute(3, 1, offsetof(SkinVertex, tint));
        attribute(5, 2, offsetof(SkinVertex, weights));
        glVertexAttribIPointer(4, 2, GL_INT, sizeof(SkinVertex), reinterpret_cast<void*>(offsetof(SkinVertex, joints)));
        glEnableVertexAttribArray(4);
        b.count = static_cast<int>(mesh.indices.size());
        people_.push_back(b);
    }
    glBindVertexArray(0);
}

AvatarRenderer::~AvatarRenderer() {
    for (const auto& b : people_) {
        glDeleteBuffers(1, &b.vbo);
        glDeleteBuffers(1, &b.ebo);
        glDeleteVertexArrays(1, &b.vao);
    }
}

void AvatarRenderer::draw(const Shader& shader, size_t person, const glm::mat4& model,
                          const std::array<glm::mat4, kJoints>& bones, const glm::vec3& shirt) const {
    const Buffers& b = people_.at(person % people_.size());
    glBindVertexArray(b.vao);
    glUniformMatrix4fv(glGetUniformLocation(shader.id(), "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(shader.id(), "bones"), kJoints, GL_FALSE, glm::value_ptr(bones[0]));
    glUniform3fv(glGetUniformLocation(shader.id(), "color"), 1, glm::value_ptr(shirt));
    glDrawElements(GL_TRIANGLES, b.count, GL_UNSIGNED_INT, nullptr);
}
