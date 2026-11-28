#include "scene/GltfExport.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <fstream>
#include <map>
#include <stdexcept>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <nlohmann/json.hpp>

#include "animation/Animator.h"
#include "scene/CubeMesh.h"

namespace {

using json = nlohmann::json;
constexpr int kFloat = 5126, kByte = 5121, kUint = 5125;

// Collects the binary buffer and the accessors that describe it.
struct Writer {
    json gltf = {{"asset", {{"version", "2.0"}, {"generator", "digital_twin"}}},
                 {"accessors", json::array()},
                 {"bufferViews", json::array()},
                 {"nodes", json::array()},
                 {"meshes", json::array()}};
    std::vector<char> bin;

    template <class T>
    int accessor(const std::vector<T>& data, int componentType, const char* type, size_t count, int target = 0) {
        while (bin.size() % 4) bin.push_back(0);
        const size_t offset = bin.size(), bytes = data.size() * sizeof(T);
        const char* raw = reinterpret_cast<const char*>(data.data());
        bin.insert(bin.end(), raw, raw + bytes);
        json view = {{"buffer", 0}, {"byteOffset", offset}, {"byteLength", bytes}};
        if (target) view["target"] = target;
        gltf["bufferViews"].push_back(view);
        gltf["accessors"].push_back({{"bufferView", gltf["bufferViews"].size() - 1},
                                     {"componentType", componentType},
                                     {"count", count},
                                     {"type", type}});
        return static_cast<int>(gltf["accessors"].size()) - 1;
    }

    // Positions and animation times must declare their range.
    void range(int accessor, const std::vector<float>& data, int components) {
        std::vector<float> low(data.begin(), data.begin() + components), high = low;
        for (size_t i = 0; i < data.size(); ++i) {
            const size_t c = i % components;
            low[c] = std::min(low[c], data[i]);
            high[c] = std::max(high[c], data[i]);
        }
        gltf["accessors"][accessor]["min"] = low;
        gltf["accessors"][accessor]["max"] = high;
    }

    void save(const std::string& path) {
        const std::filesystem::path file(path);
        const std::filesystem::path binary = std::filesystem::path(file).replace_extension(".bin");
        gltf["buffers"] = {{{"uri", binary.filename().string()}, {"byteLength", bin.size()}}};
        std::ofstream data(binary, std::ios::binary);
        data.write(bin.data(), static_cast<std::streamsize>(bin.size()));
        std::ofstream text(file);
        text << gltf.dump(1) << '\n';
        if (!data || !text) throw std::runtime_error("No se pudo escribir " + path);
    }
};

void push(std::vector<float>& out, const glm::vec2& v) { out.insert(out.end(), {v.x, v.y}); }
void push(std::vector<float>& out, const glm::vec3& v) { out.insert(out.end(), {v.x, v.y, v.z}); }

}  // namespace

void exportScene(const SceneNode& root, const std::string& path, const std::string& textureUri) {
    Writer w;
    json materials = json::array(), images = json::array(), textures = json::array();
    std::map<std::pair<int, std::string>, int> known;  // (material, colour and gloss)
    std::map<int, int> pictures;
    // One glTF node per box, returning its index.
    const auto addBox = [&](const SceneObject& object) {
        const MaterialInfo& info = materialInfo(object.material);
        const int kind = static_cast<int>(object.material);
        const json factor = {std::min(object.color.r, 1.0f), std::min(object.color.g, 1.0f),
                             std::min(object.color.b, 1.0f), 1.0f};
        const auto key = std::make_pair(kind, factor.dump());
        if (!known.count(key)) {
            json pbr = {{"baseColorFactor", factor}, {"metallicFactor", 0.0}, {"roughnessFactor", 0.9}};
            if (info.texture) {
                if (!pictures.count(kind)) {
                    images.push_back({{"uri", textureUri + info.texture + ".png"}});
                    textures.push_back({{"source", images.size() - 1}, {"sampler", 0}});
                    pictures[kind] = static_cast<int>(textures.size()) - 1;
                }
                pbr["baseColorTexture"] = {{"index", pictures[kind]}};
            }
            materials.push_back({{"name", info.texture ? info.texture : "color"}, {"pbrMetallicRoughness", pbr}});
            known[key] = static_cast<int>(materials.size()) - 1;
        }

        // Texture coordinates depend on the size of the box, so every object has its own mesh.
        std::vector<float> positions, normals, uvs;
        for (const Vertex& v : unitCube()) {
            push(positions, v.position);
            push(normals, v.normal);
            const glm::vec2 uv = boxUv(v.position, v.normal, object.scale, info.tile);
            push(uvs, glm::vec2(uv.x, 1.0f - uv.y));  // glTF counts v from the top
        }
        const size_t count = unitCube().size();
        const int position = w.accessor(positions, kFloat, "VEC3", count, 34962);
        w.range(position, positions, 3);
        json primitive = {{"attributes",
                           {{"POSITION", position},
                            {"NORMAL", w.accessor(normals, kFloat, "VEC3", count, 34962)},
                            {"TEXCOORD_0", w.accessor(uvs, kFloat, "VEC2", count, 34962)}}},
                          {"material", known[key]}};
        w.gltf["meshes"].push_back({{"primitives", json::array({primitive})}});
        const glm::quat& q = object.rotation;
        w.gltf["nodes"].push_back({{"name", object.name + " " + std::to_string(w.gltf["nodes"].size())},
                                   {"mesh", w.gltf["meshes"].size() - 1},
                                   {"translation", {object.position.x, object.position.y, object.position.z}},
                                   {"rotation", {q.x, q.y, q.z, q.w}},
                                   {"scale", {object.scale.x, object.scale.y, object.scale.z}}});
        return static_cast<int>(w.gltf["nodes"].size()) - 1;
    };

    // The same tree as in the program.
    const std::function<int(const SceneNode&)> addNode = [&](const SceneNode& node) {
        json children = json::array();
        for (const SceneObject& box : node.boxes) children.push_back(addBox(box));
        for (const SceneNode& child : node.children) children.push_back(addNode(child));
        const glm::quat& q = node.rotation;
        json written = {{"name", node.name},
                        {"translation", {node.position.x, node.position.y, node.position.z}},
                        {"rotation", {q.x, q.y, q.z, q.w}}};
        if (!children.empty()) written["children"] = children;
        w.gltf["nodes"].push_back(written);
        return static_cast<int>(w.gltf["nodes"].size()) - 1;
    };
    w.gltf["scenes"] = {{{"nodes", {addNode(root)}}}};
    w.gltf["scene"] = 0;
    w.gltf["materials"] = materials;
    if (!images.empty()) {
        w.gltf["images"] = images;
        w.gltf["textures"] = textures;
        w.gltf["samplers"] = {{{"wrapS", 33648}, {"wrapT", 33648}}};  // mirrored, as the renderer
    }
    w.save(path);
}

void exportAvatar(const SkinnedMesh& mesh, const std::string& path) {
    Writer w;
    std::vector<float> positions, normals, colors, weights;
    std::vector<std::uint8_t> bones;
    for (const SkinVertex& v : mesh.vertices) {
        push(positions, v.position);
        push(normals, v.normal);
        push(colors, v.color);
        colors.push_back(v.tint);
        weights.insert(weights.end(), {v.weights[0], v.weights[1], 0.0f, 0.0f});
        // A joint with no weight must be 0 in glTF.
        for (int k = 0; k < 4; ++k)
            bones.push_back(static_cast<std::uint8_t>(k < 2 && v.weights[k] > 0.0f ? v.joints[k] : 0));
    }
    const size_t count = mesh.vertices.size();
    const int position = w.accessor(positions, kFloat, "VEC3", count, 34962);
    w.range(position, positions, 3);
    const json attributes = {{"POSITION", position},
                             {"NORMAL", w.accessor(normals, kFloat, "VEC3", count, 34962)},
                             {"COLOR_0", w.accessor(colors, kFloat, "VEC4", count, 34962)},
                             {"JOINTS_0", w.accessor(bones, kByte, "VEC4", count, 34962)},
                             {"WEIGHTS_0", w.accessor(weights, kFloat, "VEC4", count, 34962)}};
    const int indices = w.accessor(mesh.indices, kUint, "SCALAR", mesh.indices.size(), 34963);
    w.gltf["meshes"] = {{{"primitives", {{{"attributes", attributes}, {"indices", indices}}}}}};

    // Nodes 0..kJoints-1 are the joints; the next one holds the skinned mesh.
    std::vector<float> inverse;
    json skeleton = json::array();
    for (int j = 0; j < kJoints; ++j) {
        const glm::vec3 offset = mesh.offsets[j];
        json node = {{"name", joints()[j].name}, {"translation", {offset.x, offset.y, offset.z}}};
        json children = json::array();
        for (int c = j + 1; c < kJoints; ++c)
            if (joints()[c].parent == j) children.push_back(c);
        if (!children.empty()) node["children"] = children;
        w.gltf["nodes"].push_back(node);
        skeleton.push_back(j);
        glm::vec3 rest(0.0f);
        for (int i = j; i >= 0; i = joints()[i].parent) rest += mesh.offsets[i];
        const glm::mat4 bind = glm::translate(glm::mat4(1.0f), -rest);
        inverse.insert(inverse.end(), glm::value_ptr(bind), glm::value_ptr(bind) + 16);
    }
    w.gltf["skins"] = {{{"joints", skeleton},
                        {"skeleton", 0},
                        {"inverseBindMatrices", w.accessor(inverse, kFloat, "MAT4", kJoints)}}};
    w.gltf["nodes"].push_back({{"name", "avatar"}, {"mesh", 0}, {"skin", 0}});
    w.gltf["scenes"] = {{{"nodes", {0, kJoints}}}};
    w.gltf["scene"] = 0;

    json animations = json::array();
    for (ClipId clip : {ClipId::Idle, ClipId::Walk, ClipId::Turn, ClipId::React, ClipId::Run}) {
        const int frames = static_cast<int>(clipSeconds(clip) * 20.0f) + 1;  // 20 samples per second
        std::vector<float> times;
        std::vector<Pose> poses;
        for (int f = 0; f < frames; ++f) {
            const float t = clipSeconds(clip) * f / (frames - 1);
            times.push_back(t);
            poses.push_back(sampleClip(clip, f == frames - 1 ? 0.0f : t));  // closes the loop
        }
        const int input = w.accessor(times, kFloat, "SCALAR", times.size());
        w.range(input, times, 1);
        json samplers = json::array(), channels = json::array();
        const auto channel = [&](int node, const char* what, const std::vector<float>& values, const char* type) {
            samplers.push_back({{"input", input}, {"output", w.accessor(values, kFloat, type, times.size())}});
            channels.push_back({{"sampler", samplers.size() - 1}, {"target", {{"node", node}, {"path", what}}}});
        };
        for (int j = 0; j < kJoints; ++j) {
            std::vector<float> values;
            for (const Pose& pose : poses) {
                const glm::quat& q = pose.rotation[j];
                values.insert(values.end(), {q.x, q.y, q.z, q.w});
            }
            channel(j, "rotation", values, "VEC4");
        }
        std::vector<float> bob;
        for (const Pose& pose : poses) push(bob, mesh.offsets[Hips] + pose.shift[Hips]);
        channel(Hips, "translation", bob, "VEC3");
        animations.push_back({{"name", clipName(clip)}, {"samplers", samplers}, {"channels", channels}});
    }
    w.gltf["animations"] = animations;
    w.save(path);
}
