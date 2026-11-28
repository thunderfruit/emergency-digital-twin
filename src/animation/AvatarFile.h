#pragma once
#include <string>

#include "animation/AvatarMesh.h"

// Loads a skinned person (glTF) with Assimp. Its bones must carry the names of joints() and have no
// rest rotation; two influences per vertex are kept. Colours come from COLOR_0 (alpha: shirt tint)
// or from the material. Throws with the reason if the file does not fit.
SkinnedMesh loadAvatar(const std::string& path);

// Triangles Assimp finds in a file, to check what we export.
size_t countGltfTriangles(const std::string& path);
