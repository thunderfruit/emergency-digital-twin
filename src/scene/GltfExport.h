#pragma once
#include <string>
#include <vector>

#include "animation/AvatarMesh.h"
#include "scene/SceneNode.h"

// glTF 2.0 as <name>.gltf plus <name>.bin next to it. Both throw if they cannot write.
// textureUri: path from the .gltf to the folder with the pictures, ending in '/'.
void exportScene(const SceneNode& root, const std::string& path, const std::string& textureUri);
// Mesh, skeleton, skin and the four clips. COLOR_0 alpha carries SkinVertex::tint.
void exportAvatar(const SkinnedMesh& mesh, const std::string& path);
