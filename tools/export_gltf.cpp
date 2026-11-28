// Writes the building and the placeholder avatars as glTF.
// Usage: twin_export [assets folder]
#include <filesystem>
#include <iostream>

#include "scene/Floor3.h"
#include "scene/GltfExport.h"

int main(int argc, char** argv) {
    try {
        const std::filesystem::path assets = argc > 1 ? argv[1] : ASSET_DIR;
        std::filesystem::create_directories(assets / "environment");
        std::filesystem::create_directories(assets / "avatars");
        exportScene(makeFloor3().root, (assets / "environment" / "pool_floor3.gltf").string(), "../textures/");
        for (int i = 0; i < kAvatarCount; ++i)
            exportAvatar(buildAvatar(i), (assets / "avatars" / ("placeholder" + std::to_string(i + 1) + ".gltf")).string());
        std::cout << "glTF escritos en " << assets.string() << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
