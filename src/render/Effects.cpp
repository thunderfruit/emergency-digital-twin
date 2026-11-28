#include "render/Effects.h"

#include <algorithm>
#include <stdexcept>
#include <string>

#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace {

unsigned texture(GLint internal, GLenum format, GLenum type, int width, int height, GLint filter) {
    unsigned id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, internal, width, height, 0, format, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return id;
}

void complete() {
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Framebuffer incompleto");
}

// Radius of the sphere around the box: the sun camera must hold it from any direction.
float reach(const glm::vec3& low, const glm::vec3& high) { return glm::length(high - low) * 0.5f; }

}  // namespace

ShadowMap::ShadowMap() {
    depth_ = texture(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, kSize, kSize, GL_LINEAR);
    // The sampler compares for us and averages the four neighbours.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    glGenFramebuffers(1, &frame_);
    glBindFramebuffer(GL_FRAMEBUFFER, frame_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth_, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    complete();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

ShadowMap::~ShadowMap() {
    glDeleteFramebuffers(1, &frame_);
    glDeleteTextures(1, &depth_);
}

glm::mat4 ShadowMap::sunView(const glm::vec3& direction, const glm::vec3& low, const glm::vec3& high) {
    const glm::vec3 centre = (low + high) * 0.5f;
    return glm::lookAt(centre - glm::normalize(direction) * reach(low, high), centre, glm::vec3(0.0f, 0.0f, -1.0f));
}

glm::mat4 ShadowMap::sunProjection(const glm::vec3& low, const glm::vec3& high) {
    const float r = reach(low, high);
    return glm::ortho(-r, r, -r, r, 0.0f, 2.0f * r);
}

void ShadowMap::begin() const {
    glBindFramebuffer(GL_FRAMEBUFFER, frame_);
    glViewport(0, 0, kSize, kSize);
    glClear(GL_DEPTH_BUFFER_BIT);
}

void ShadowMap::bind(int unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, depth_);
    glActiveTexture(GL_TEXTURE0);
}

AmbientOcclusion::AmbientOcclusion(const char* directory)
    : occlude_(std::string(directory) + "/screen.vert", std::string(directory) + "/ssao.frag"),
      composite_(std::string(directory) + "/screen.vert", std::string(directory) + "/composite.frag") {
    glGenVertexArrays(1, &vao_);
}

AmbientOcclusion::~AmbientOcclusion() {
    resize(0, 0);
    glDeleteVertexArrays(1, &vao_);
}

// Textures the size of the window; remade when it changes, released with size 0.
void AmbientOcclusion::resize(int width, int height) {
    glDeleteFramebuffers(1, &scene_);
    glDeleteFramebuffers(1, &half_);
    glDeleteTextures(1, &color_);
    glDeleteTextures(1, &depth_);
    glDeleteTextures(1, &occlusion_);
    scene_ = half_ = color_ = depth_ = occlusion_ = 0;
    width_ = width;
    height_ = height;
    if (width <= 0 || height <= 0) return;

    color_ = texture(GL_RGB8, GL_RGB, GL_UNSIGNED_BYTE, width, height, GL_NEAREST);
    depth_ = texture(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, width, height, GL_NEAREST);
    glGenFramebuffers(1, &scene_);
    glBindFramebuffer(GL_FRAMEBUFFER, scene_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color_, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth_, 0);
    complete();
    // The occlusion at half the resolution: a quarter of the work, and it is blurred anyway.
    occlusion_ = texture(GL_R8, GL_RED, GL_UNSIGNED_BYTE, std::max(width / 2, 1), std::max(height / 2, 1), GL_LINEAR);
    glGenFramebuffers(1, &half_);
    glBindFramebuffer(GL_FRAMEBUFFER, half_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, occlusion_, 0);
    complete();
}

void AmbientOcclusion::begin(int width, int height) {
    if (width != width_ || height != height_) resize(width, height);
    glBindFramebuffer(GL_FRAMEBUFFER, scene_);
}

void AmbientOcclusion::end(const glm::mat4& projection) {
    glBindVertexArray(vao_);
    glDisable(GL_DEPTH_TEST);

    glBindFramebuffer(GL_FRAMEBUFFER, half_);
    glViewport(0, 0, std::max(width_ / 2, 1), std::max(height_ / 2, 1));
    occlude_.use();
    const auto at = [](const Shader& s, const char* name) { return glGetUniformLocation(s.id(), name); };
    glUniform1i(at(occlude_, "depthMap"), 0);
    glUniformMatrix4fv(at(occlude_, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniformMatrix4fv(at(occlude_, "inverseProjection"), 1, GL_FALSE, glm::value_ptr(glm::inverse(projection)));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depth_);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width_, height_);
    composite_.use();
    glUniform1i(at(composite_, "colorMap"), 0);
    glUniform1i(at(composite_, "depthMap"), 1);
    glUniform1i(at(composite_, "occlusionMap"), 2);
    const unsigned maps[] = {color_, depth_, occlusion_};
    for (int unit = 0; unit < 3; ++unit) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, maps[unit]);
    }
    glActiveTexture(GL_TEXTURE0);
    // Depth test on but always passing, so gl_FragDepth is stored.
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_ALWAYS);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDepthFunc(GL_LESS);
}

FireParticles::FireParticles(const char* directory)
    : shader_(std::string(directory) + "/particle.vert", std::string(directory) + "/particle.frag") {
    glGenVertexArrays(1, &vao_);
}

FireParticles::~FireParticles() { glDeleteVertexArrays(1, &vao_); }

void FireParticles::draw(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& centre, float radius,
                         float time, float light) const {
    shader_.use();
    const auto at = [this](const char* name) { return glGetUniformLocation(shader_.id(), name); };
    glUniformMatrix4fv(at("view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(at("projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3fv(at("centre"), 1, glm::value_ptr(centre));
    glUniform1f(at("radius"), radius);
    glUniform1f(at("time"), time);
    glUniform1f(at("light"), light);
    glBindVertexArray(vao_);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);  // hidden by walls, but they do not hide each other

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUniform1i(at("flame"), 0);
    glDrawArrays(GL_TRIANGLES, 0, 6 * 220);
    // Blended, not added: overlapping flames keep their colour instead of burning out to white.
    glUniform1i(at("flame"), 1);
    glDrawArrays(GL_TRIANGLES, 0, 6 * 160);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}
