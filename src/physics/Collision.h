#pragma once
#include <vector>
#include <glm/glm.hpp>

// Axis-aligned rectangle on the floor plane: x -> x, y -> z.
struct Box2 {
    glm::vec2 min, max;
};

// Uniform grid over static boxes: a query only looks at the cells around the point, instead of
// testing every wall and table for every agent at every step.
class SpatialGrid {
public:
    explicit SpatialGrid(const std::vector<Box2>& boxes, float cell = 2.0f);
    std::vector<int> near(const glm::vec2& point, float radius) const;  // sorted, no repeats
    const std::vector<Box2>& boxes() const { return boxes_; }

private:
    std::vector<Box2> boxes_;
    std::vector<std::vector<int>> cells_;
    glm::vec2 origin_{0.0f};
    float cell_;
    int columns_ = 0, rows_ = 0;
};

// Pushes a circle out of the static boxes and the moving ones.
void resolveCircle(glm::vec2& centre, float radius, const SpatialGrid& walls, const std::vector<Box2>& moving);

constexpr float kCameraRadius = 0.25f;

// Where the walking camera ends up going from `from` to `to`: it slides along walls and tables.
// Above the storey or below it the camera flies freely.
glm::vec3 slideCamera(const glm::vec3& from, const glm::vec3& to, const SpatialGrid& walls);
