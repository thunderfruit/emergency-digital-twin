#include <cstdlib>
#include <filesystem>
#include <iostream>

#include "scene/Floor3.h"
#include "scene/Material.h"
#include "physics/Collision.h"

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

static bool near(const glm::vec2& a, const glm::vec2& b) { return glm::length(a - b) < 1e-4f; }

int main() {
    const glm::vec3 scale(4.0f, 2.0f, 6.0f);
    // Stretched: bottom left of the front face is (0, 0), top right (1, 1).
    CHECK(near(boxUv({-0.5f, -0.5f, 0.5f}, {0, 0, 1}, scale, {0, 0}), {0, 0}));
    CHECK(near(boxUv({0.5f, 0.5f, 0.5f}, {0, 0, 1}, scale, {0, 0}), {1, 1}));
    // On the +X face u grows towards -Z, which is to the right when looking at it.
    CHECK(near(boxUv({0.5f, -0.5f, 0.5f}, {1, 0, 0}, scale, {0, 0}), {0, 0}));
    CHECK(near(boxUv({0.5f, 0.5f, -0.5f}, {1, 0, 0}, scale, {0, 0}), {1, 1}));
    // Tiled: repetitions follow metres, so a 4 m wide face with 2 m tiles holds two of them.
    const glm::vec2 from = boxUv({-0.5f, -0.5f, 0.5f}, {0, 0, 1}, scale, {2, 1});
    const glm::vec2 to = boxUv({0.5f, 0.5f, 0.5f}, {0, 0, 1}, scale, {2, 1});
    CHECK(near(to - from, {2, 2}));
    // Top faces use X and Z.
    CHECK(near(boxUv({0.5f, 0.5f, -0.5f}, {0, 1, 0}, scale, {0, 0}), {1, 1}));

    // The camera stops at walls, even in one long step, and flies freely above the building.
    const SpatialGrid wall({{{2.0f, -5.0f}, {2.15f, 5.0f}}});
    const glm::vec3 stopped = slideCamera({0.0f, 1.6f, 0.0f}, {4.0f, 1.6f, 0.0f}, wall);
    CHECK(stopped.x <= 2.0f - kCameraRadius + 1e-3f && stopped.x > 1.5f);
    const glm::vec3 slid = slideCamera({1.5f, 1.6f, 0.0f}, {3.0f, 1.6f, 1.0f}, wall);
    CHECK(slid.x < 2.0f && slid.z > 0.9f);
    CHECK(slideCamera({0.0f, 6.0f, 0.0f}, {4.0f, 6.0f, 0.0f}, wall).x == 4.0f);

    // Hierarchy: a child is placed relative to its parent, so moving or turning the parent carries it.
    SceneNode parent{"parent"};
    parent.position = {10.0f, 0.0f, 0.0f};
    parent.rotation = glm::angleAxis(glm::radians(90.0f), glm::vec3(0, 1, 0));
    SceneNode child{"child"};
    child.position = {1.0f, 0.0f, 0.0f};
    child.boxes = {makeBox("b", {1.0f, 0.0f, 0.0f}, {1, 1, 1}, {1, 1, 1})};
    parent.children = {child};
    std::vector<SceneObject> placed;
    flatten(parent, placed);
    CHECK(placed.size() == 1);
    CHECK(glm::length(placed[0].position - glm::vec3(10.0f, 0.0f, -2.0f)) < 1e-4f);  // +X turned to -Z
    CHECK(glm::length(placed[0].rotation * glm::vec3(1, 0, 0) - glm::vec3(0, 0, -1)) < 1e-4f);

    // The building is that tree, and its five classroom doors swing on their hinges.
    const Floor3 floor = makeFloor3();
    std::vector<SceneObject> flat;
    flatten(floor.root, flat);
    CHECK(flat.size() == floor.objects.size() && floor.root.children.size() >= 4);
    for (size_t i = 0; i < flat.size(); ++i)
        CHECK(flat[i].name == floor.objects[i].name && glm::length(flat[i].position - floor.objects[i].position) < 1e-4f);
    CHECK(floor.doors.size() == 5);
    for (const auto& door : floor.doors) {
        CHECK(door.object < floor.objects.size() && floor.objects[door.object].name == "hoja");
        const SceneObject open = floor.objects[door.object], closed = doorLeaf(door, true);
        // Closed, the leaf lies across the opening: it moves by its own width.
        CHECK(glm::length(closed.position - open.position) > 0.7f);
        CHECK(glm::length(doorLeaf(door, false).position - open.position) < 1e-4f);
        const glm::vec3 passage = (floor.graph.nodes[floor.graph.edges[door.edge].from] +
                                   floor.graph.nodes[floor.graph.edges[door.edge].to]) * 0.5f;
        CHECK(std::abs(closed.position.x - passage.x) < 0.6f);
    }

    // Every open classroom has a ceiling and its own light, and its windows are glass to see through.
    int roofs = 0, panes = 0, inside = 0;
    for (const auto& object : floor.objects) {
        roofs += object.name == "techo";
        panes += object.name == "vidrio";
        if (object.name == "vidrio") CHECK(materialInfo(object.material).transparent);
        // Nothing opaque stands behind a pane at its own height.
        if (object.name != "vidrio") continue;
        for (const auto& wall : floor.objects)
            if (wall.name == "pared") {
                const bool overlaps = std::abs(wall.position.x - object.position.x) < (wall.scale.x + object.scale.x) / 2 - 0.05f &&
                                      std::abs(wall.position.z - object.position.z) < (wall.scale.z + object.scale.z) / 2;
                if (overlaps) CHECK(wall.position.y + wall.scale.y / 2 <= object.position.y - object.scale.y / 2 + 1e-3f);
            }
    }
    CHECK(roofs == 5 && panes == 5);
    for (const auto& light : floor.lights) inside += light.type == Light::Type::Point && std::abs(light.position.z - floor.freeStart.z) > 4.0f;
    CHECK(inside == 5 && floor.lights.size() <= Light::kMax);
    for (int i = 1; i < static_cast<int>(Material::Count); ++i)
        if (materialInfo(static_cast<Material>(i)).normalMap)
            CHECK(std::filesystem::exists(std::string(ASSET_DIR "/textures/") + materialInfo(static_cast<Material>(i)).texture + "_n.png"));
    CHECK(materialInfo(Material::Brick).normalMap && materialInfo(Material::Floor).normalMap);

    // Every material has its picture, and the building uses several of them.
    int used[static_cast<int>(Material::Count)] = {};
    for (const auto& object : floor.objects) ++used[static_cast<int>(object.material)];
    for (int i = 1; i < static_cast<int>(Material::Count); ++i) {
        const auto& info = materialInfo(static_cast<Material>(i));
        CHECK(info.texture != nullptr);
        CHECK(std::filesystem::exists(std::string(ASSET_DIR "/textures/") + info.texture + ".png"));
        if (!used[i]) std::cerr << "unused material " << info.texture << '\n';
        CHECK(used[i] > 0);
    }
}
