#pragma once
#include <vector>
#include <glm/glm.hpp>

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 tangent;  // direction of increasing u on the face
};

// Unit cube: 12 triangles, counter-clockwise seen from outside. Shared by drawing and picking.
inline const std::vector<Vertex>& unitCube() {
    static const std::vector<Vertex> cube = [] {
        std::vector<Vertex> data;
        for (int axis = 0; axis < 3; ++axis) {
            for (float side : {-1.0f, 1.0f}) {
                glm::vec3 n(0.0f), u(0.0f), v(0.0f);
                n[axis] = side;
                u[(axis + 1) % 3] = side;  // keeps the winding on both sides
                v[(axis + 2) % 3] = 1.0f;
                const glm::vec2 corners[] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
                for (const auto& c : corners) data.push_back({(n + u * c.x + v * c.y) * 0.5f, n, u});
            }
        }
        return data;
    }();
    return cube;
}
