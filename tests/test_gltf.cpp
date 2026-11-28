#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

#include "animation/AvatarFile.h"
#include "scene/Floor3.h"
#include "scene/GltfExport.h"

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

int main() {
    const auto folder = std::filesystem::temp_directory_path() / "twin_gltf_test";
    std::filesystem::create_directories(folder);

    // A person written to glTF and read back with Assimp is the same person.
    const std::string path = (folder / "person.gltf").string();
    const SkinnedMesh original = buildAvatar(2);
    exportAvatar(original, path);
    const SkinnedMesh loaded = loadAvatar(path);
    CHECK(loaded.indices.size() == original.indices.size());
    for (int j = 0; j < kJoints; ++j) CHECK(glm::length(loaded.offsets[j] - original.offsets[j]) < 1e-4f);
    // Same surface posed the same way, whatever order the loader kept the vertices in.
    Pose pose;
    pose.rotation[ArmL] = glm::angleAxis(1.2f, glm::vec3(0, 0, 1));
    pose.rotation[ShinR] = glm::angleAxis(0.7f, glm::vec3(1, 0, 0));
    const auto a = skinMatrices(pose, original.offsets), b = skinMatrices(pose, loaded.offsets);
    for (size_t i = 0; i < original.indices.size(); ++i) {
        const SkinVertex& u = original.vertices[original.indices[i]];
        const SkinVertex& v = loaded.vertices[loaded.indices[i]];
        CHECK(glm::length(skinPosition(u, a) - skinPosition(v, b)) < 1e-3f);
        CHECK(glm::length(u.color - v.color) < 1e-3f && std::abs(u.tint - v.tint) < 1e-3f);
    }

    bool failed = false;
    try {
        loadAvatar((folder / "missing.gltf").string());
    } catch (const std::exception&) {
        failed = true;
    }
    CHECK(failed);

    // The building is written with one node per object, grouped by kind.
    const Floor3 floor = makeFloor3();
    const std::string scene = (folder / "floor.gltf").string();
    exportScene(floor.root, scene, "textures/");
    std::ifstream file(scene);
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    CHECK(text.find("\"aulas norte\"") != std::string::npos && text.find("\"puerta aula 306\"") != std::string::npos && text.find("textures/brick.png") != std::string::npos);
    CHECK(std::filesystem::file_size(folder / "floor.bin") > 1000);
    CHECK(countGltfTriangles(scene) == floor.objects.size() * 12);

    std::filesystem::remove_all(folder);
}
