#include "physics/Collision.h"

#include <algorithm>
#include <cmath>

SpatialGrid::SpatialGrid(const std::vector<Box2>& boxes, float cell) : boxes_(boxes), cell_(cell) {
    if (boxes_.empty()) return;
    glm::vec2 low = boxes_[0].min, high = boxes_[0].max;
    for (const auto& box : boxes_) {
        low = glm::min(low, box.min);
        high = glm::max(high, box.max);
    }
    origin_ = low;
    columns_ = static_cast<int>((high.x - low.x) / cell_) + 1;
    rows_ = static_cast<int>((high.y - low.y) / cell_) + 1;
    cells_.resize(static_cast<size_t>(columns_) * rows_);
    for (size_t i = 0; i < boxes_.size(); ++i) {
        const glm::ivec2 from((boxes_[i].min - origin_) / cell_), to((boxes_[i].max - origin_) / cell_);
        for (int y = from.y; y <= to.y; ++y)
            for (int x = from.x; x <= to.x; ++x) cells_[static_cast<size_t>(y) * columns_ + x].push_back(static_cast<int>(i));
    }
}

std::vector<int> SpatialGrid::near(const glm::vec2& point, float radius) const {
    std::vector<int> found;
    if (cells_.empty()) return found;
    const auto cellOf = [this](float value, float origin, int count) {
        return std::clamp(static_cast<int>(std::floor((value - origin) / cell_)), 0, count - 1);
    };
    for (int y = cellOf(point.y - radius, origin_.y, rows_); y <= cellOf(point.y + radius, origin_.y, rows_); ++y)
        for (int x = cellOf(point.x - radius, origin_.x, columns_); x <= cellOf(point.x + radius, origin_.x, columns_); ++x)
            for (int i : cells_[static_cast<size_t>(y) * columns_ + x]) {
                const glm::vec2 closest = glm::clamp(point, boxes_[i].min, boxes_[i].max);
                if (glm::distance(point, closest) <= radius) found.push_back(i);
            }
    std::sort(found.begin(), found.end());
    found.erase(std::unique(found.begin(), found.end()), found.end());
    return found;
}

namespace {

void pushOut(glm::vec2& centre, float radius, const Box2& box) {
    const glm::vec2 closest = glm::clamp(centre, box.min, box.max);
    const glm::vec2 away = centre - closest;
    const float distance = glm::length(away);
    if (distance >= radius) return;
    if (distance > 1e-5f) {
        centre = closest + away * (radius / distance);
        return;
    }
    // Centre inside the box: leave by the nearest side.
    const float left = centre.x - box.min.x, right = box.max.x - centre.x;
    const float back = centre.y - box.min.y, front = box.max.y - centre.y;
    const float smallest = std::min({left, right, back, front});
    if (smallest == left) centre.x = box.min.x - radius;
    else if (smallest == right) centre.x = box.max.x + radius;
    else if (smallest == back) centre.y = box.min.y - radius;
    else centre.y = box.max.y + radius;
}

}  // namespace

void resolveCircle(glm::vec2& centre, float radius, const SpatialGrid& walls, const std::vector<Box2>& moving) {
    for (const auto& box : moving) pushOut(centre, radius, box);
    // Walls last, so nothing can push an agent into one. Twice for corners.
    for (int pass = 0; pass < 2; ++pass)
        for (int i : walls.near(centre, radius)) pushOut(centre, radius, walls.boxes()[i]);
}

glm::vec3 slideCamera(const glm::vec3& from, const glm::vec3& to, const SpatialGrid& walls) {
    if (to.y < 0.0f || to.y > 3.2f) return to;
    // Short steps, so a slow frame cannot jump over a thin wall.
    const glm::vec2 move(to.x - from.x, to.z - from.z);
    const int steps = 1 + static_cast<int>(glm::length(move) / 0.1f);
    glm::vec2 at(from.x, from.z);
    for (int i = 0; i < steps; ++i) {
        at += move / static_cast<float>(steps);
        resolveCircle(at, kCameraRadius, walls, {});
    }
    return {at.x, to.y, at.y};
}
