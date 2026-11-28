#pragma once
#include <optional>
#include <vector>
#include <glm/glm.hpp>

#include "scene/CubeMesh.h"
#include "scene/SceneObject.h"

struct Ray {
    glm::vec3 origin{0.0f};             // on the near plane
    glm::vec3 direction{0, 0, -1};      // unit length
    float length = 0.0f;                // up to the far plane
};

struct Hit {
    int object = 0;    // index in the object list
    int triangle = 0;  // index in the mesh
    int vertex = 0;    // vertex of that triangle closest to the point
    float distance = 0.0f;
    glm::vec3 point{0.0f};  // world
};

// x, y: pixel from the top left, as the mouse reports it.
Ray rayFromPixel(float x, float y, int width, int height, const glm::mat4& view, const glm::mat4& projection);

// Moller-Trumbore. Distance along the ray, if it crosses the triangle ahead of the origin.
std::optional<float> intersectTriangle(const Ray& ray, const glm::vec3& a, const glm::vec3& b, const glm::vec3& c);

// shortcut: tests every triangle; add the spatial grid when the floor model is loaded.
std::optional<Hit> pick(const std::vector<SceneObject>& objects, const std::vector<Vertex>& mesh, const Ray& ray);
