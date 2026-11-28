#include "render/SceneRenderer.h"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include <stb_image.h>

#include "scene/CubeMesh.h"

namespace {

unsigned loadTexture(const std::string& path) {
    stbi_set_flip_vertically_on_load(1);  // v = 0 is the bottom of the picture
    int width = 0, height = 0, channels = 0;
    unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);
    if (!pixels) throw std::runtime_error("No se pudo cargar la textura " + path);
    unsigned id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    stbi_image_free(pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    // Mirrored: crops of photos meet themselves without a visible seam.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return id;
}

}  // namespace

SceneRenderer::SceneRenderer(const std::string& textureDir) {
    for (int i = 1; i < static_cast<int>(Material::Count); ++i) {
        const MaterialInfo& info = materialInfo(static_cast<Material>(i));
        textures_[i] = loadTexture(textureDir + "/" + info.texture + ".png");
        if (info.normalMap) normals_[i] = loadTexture(textureDir + "/" + info.texture + "_n.png");
    }
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, unitCube().size() * sizeof(Vertex), unitCube().data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
}

SceneRenderer::~SceneRenderer() {
    glDeleteTextures(static_cast<GLsizei>(Material::Count), textures_);
    glDeleteTextures(static_cast<GLsizei>(Material::Count), normals_);
    glDeleteBuffers(1, &vbo_);
    glDeleteVertexArrays(1, &vao_);
}

void SceneRenderer::drawOne(const Shader& shader, const SceneObject& object, bool normalMaps) const {
    const auto at = [&shader](const char* name) { return glGetUniformLocation(shader.id(), name); };
    const MaterialInfo& material = materialInfo(object.material);
    const int kind = static_cast<int>(object.material);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, normals_[kind]);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textures_[kind]);
    glUniform1i(at("textured"), material.texture != nullptr);
    glUniform1i(at("bumped"), normalMaps && material.normalMap);
    glUniform2fv(at("tile"), 1, glm::value_ptr(material.tile));
    glUniformMatrix4fv(at("model"), 1, GL_FALSE, glm::value_ptr(object.model()));
    glUniform3fv(at("color"), 1, glm::value_ptr(object.color));
    glUniform1f(at("specularStrength"), object.specular);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(unitCube().size()));
}

void SceneRenderer::draw(const Shader& shader, const std::vector<SceneObject>& objects, size_t hiddenFrom,
                         size_t hidden, bool normalMaps) const {
    glBindVertexArray(vao_);
    glUniform1i(glGetUniformLocation(shader.id(), "diffuseMap"), 0);
    glUniform1i(glGetUniformLocation(shader.id(), "normalMap"), 1);
    glUniform1f(glGetUniformLocation(shader.id(), "opacity"), 1.0f);
    for (size_t i = 0; i < objects.size(); ++i) {
        if (i >= hiddenFrom && i < hiddenFrom + hidden) continue;
        if (materialInfo(objects[i].material).transparent) continue;
        drawOne(shader, objects[i], normalMaps);
    }
}

void SceneRenderer::drawGlass(const Shader& shader, const std::vector<SceneObject>& objects,
                              const glm::vec3& eye) const {
    std::vector<std::pair<float, size_t>> panes;
    for (size_t i = 0; i < objects.size(); ++i)
        if (materialInfo(objects[i].material).transparent)
            panes.push_back({glm::distance(eye, objects[i].position), i});
    std::sort(panes.rbegin(), panes.rend());  // blending is only right from back to front
    glBindVertexArray(vao_);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    for (const auto& pane : panes) drawOne(shader, objects[pane.second], false);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}
