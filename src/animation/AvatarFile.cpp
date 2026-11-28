#include "animation/AvatarFile.h"

#include <cmath>
#include <stdexcept>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

// shortcut: no textures and no rest rotations in the bones; add both when the first scan shows
// what the capture tool really produces.

namespace {

const aiScene* read(Assimp::Importer& importer, const std::string& path) {
    const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_GenSmoothNormals);
    if (!scene || scene->mNumMeshes == 0) throw std::runtime_error("No se pudo cargar " + path + ": " + importer.GetErrorString());
    return scene;
}

int jointNamed(const std::string& name) {
    for (int j = 0; j < kJoints; ++j)
        if (name == joints()[j].name) return j;
    throw std::runtime_error("Hueso desconocido en el avatar: " + name);
}

}  // namespace

size_t countGltfTriangles(const std::string& path) {
    Assimp::Importer importer;
    const aiScene* scene = read(importer, path);
    size_t faces = 0;
    for (unsigned m = 0; m < scene->mNumMeshes; ++m) faces += scene->mMeshes[m]->mNumFaces;
    return faces;
}

SkinnedMesh loadAvatar(const std::string& path) {
    Assimp::Importer importer;
    const aiScene* scene = read(importer, path);
    SkinnedMesh out;
    glm::vec3 rest[kJoints];
    bool placed[kJoints] = {};

    for (unsigned m = 0; m < scene->mNumMeshes; ++m) {
        const aiMesh& mesh = *scene->mMeshes[m];
        if (!mesh.HasBones()) throw std::runtime_error("El avatar no tiene huesos: " + path);
        const unsigned base = static_cast<unsigned>(out.vertices.size());
        aiColor4D diffuse(0.8f, 0.8f, 0.8f, 1.0f);
        scene->mMaterials[mesh.mMaterialIndex]->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse);
        for (unsigned i = 0; i < mesh.mNumVertices; ++i) {
            const aiVector3D p = mesh.mVertices[i], n = mesh.mNormals[i];
            const bool painted = mesh.HasVertexColors(0);
            const aiColor4D c = painted ? mesh.mColors[0][i] : diffuse;
            out.vertices.push_back({{p.x, p.y, p.z}, {n.x, n.y, n.z}, {c.r, c.g, c.b}, painted ? c.a : 0.0f,
                                    {0, 0}, {0.0f, 0.0f}});
        }
        for (unsigned b = 0; b < mesh.mNumBones; ++b) {
            const aiBone& bone = *mesh.mBones[b];
            const int joint = jointNamed(bone.mName.C_Str());
            const aiMatrix4x4& o = bone.mOffsetMatrix;  // row major, model to bone
            if (std::abs(o.a1 - 1) > 1e-3f || std::abs(o.b2 - 1) > 1e-3f || std::abs(o.c3 - 1) > 1e-3f)
                throw std::runtime_error("El hueso " + std::string(bone.mName.C_Str()) + " tiene rotacion de reposo");
            rest[joint] = {-o.a4, -o.b4, -o.c4};
            placed[joint] = true;
            for (unsigned w = 0; w < bone.mNumWeights; ++w) {
                SkinVertex& v = out.vertices[base + bone.mWeights[w].mVertexId];
                const float weight = bone.mWeights[w].mWeight;
                const int slot = v.weights[0] <= v.weights[1] ? 0 : 1;  // keep the two strongest
                if (weight > v.weights[slot]) {
                    v.joints[slot] = joint;
                    v.weights[slot] = weight;
                }
            }
        }
        for (unsigned f = 0; f < mesh.mNumFaces; ++f)
            for (unsigned k = 0; k < mesh.mFaces[f].mNumIndices; ++k) out.indices.push_back(base + mesh.mFaces[f].mIndices[k]);
    }
    for (SkinVertex& v : out.vertices) {
        const float total = v.weights[0] + v.weights[1];
        if (total <= 0.0f) throw std::runtime_error("Hay vertices sin hueso en " + path);
        v.weights = {v.weights[0] / total, v.weights[1] / total};
    }
    // A joint that moves no vertex does not appear as a bone: it keeps the standard offset.
    for (int j = 0; j < kJoints; ++j) {
        const int parent = joints()[j].parent;
        if (!placed[j]) rest[j] = (parent < 0 ? glm::vec3(0.0f) : rest[parent]) + joints()[j].offset;
        out.offsets[j] = parent < 0 ? rest[j] : rest[j] - rest[parent];
    }
    return out;
}
