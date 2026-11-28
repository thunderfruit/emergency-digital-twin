#include "animation/AvatarMesh.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr int kSides = 10;
constexpr float kPi = 3.14159265f;

struct Builder {
    SkinnedMesh mesh;

    // Joins two rings of kSides vertices; ring b is the one further along the axis.
    void stitch(unsigned a, unsigned b) {
        for (int i = 0; i < kSides; ++i) {
            const unsigned j = (i + 1) % kSides;
            for (unsigned index : {a + i, a + j, b + j, a + i, b + j, b + i}) mesh.indices.push_back(index);
        }
    }

    // A ring around `centre`, in the plane of u and v; u x v points along the axis.
    unsigned ring(const glm::vec3& centre, const glm::vec3& u, const glm::vec3& v, float ru, float rv,
                  const glm::vec3& color, float tint, std::array<int, 2> bones, float second) {
        const unsigned first = static_cast<unsigned>(mesh.vertices.size());
        for (int i = 0; i < kSides; ++i) {
            const float angle = 2.0f * kPi * i / kSides;
            const float c = std::cos(angle), s = std::sin(angle);
            mesh.vertices.push_back({centre + u * (c * ru) + v * (s * rv),
                                     glm::normalize(u * (c / std::max(ru, 1e-3f)) + v * (s / std::max(rv, 1e-3f))),
                                     color, tint, bones, {1.0f - second, second}});
        }
        return first;
    }

    // A limb from one joint to another. Near each end it shares its weight with the neighbour, which
    // is what bends the surface smoothly instead of splitting it (linear blend skinning).
    void tube(const glm::vec3& from, const glm::vec3& to, float radiusFrom, float radiusTo, int bone,
              int before, int after, const glm::vec3& color, float tint = 0.0f) {
        const glm::vec3 axis = glm::normalize(to - from);
        const glm::vec3 helper = std::abs(axis.z) < 0.9f ? glm::vec3(0, 0, 1) : glm::vec3(1, 0, 0);
        const glm::vec3 u = glm::normalize(glm::cross(helper, axis)), v = glm::cross(axis, u);
        const float at[] = {0.0f, 0.18f, 0.5f, 0.82f, 1.0f};
        const float other[] = {0.5f, 0.2f, 0.0f, 0.2f, 0.5f};
        unsigned previous = 0;
        for (int i = 0; i < 5; ++i) {
            const float radius = radiusFrom + (radiusTo - radiusFrom) * at[i];
            const unsigned next = ring(glm::mix(from, to, at[i]), u, v, radius, radius, color, tint,
                                       {bone, i < 2 ? before : after}, other[i]);
            if (i) stitch(previous, next);
            previous = next;
        }
        blob(from, glm::vec3(radiusFrom * 0.9f), bone, color, tint);
        blob(to, glm::vec3(radiusTo * 0.9f), bone, color, tint);
    }

    // An ellipsoid moved by one joint.
    void blob(const glm::vec3& centre, const glm::vec3& radius, int bone, const glm::vec3& color, float tint = 0.0f) {
        constexpr int kStacks = 7;
        unsigned previous = 0;
        for (int i = 0; i <= kStacks; ++i) {
            const float latitude = kPi * i / kStacks - kPi / 2;
            const float r = std::max(std::cos(latitude), 0.0f);
            const unsigned next = ring(centre + glm::vec3(0, std::sin(latitude) * radius.y, 0), {0, 0, 1}, {1, 0, 0},
                                       radius.z * r, radius.x * r, color, tint, {bone, bone}, 0.0f);
            // The two directions are not equal, so the normal needs the ellipsoid gradient.
            for (int k = 0; k < kSides; ++k) {
                SkinVertex& vertex = mesh.vertices[next + k];
                vertex.normal = glm::normalize((vertex.position - centre) / (radius * radius));
            }
            if (i) stitch(previous, next);
            previous = next;
        }
    }

    // A lip: a thin bar whose middle follows `middle` and whose ends follow the two corners.
    void lip(const glm::vec3& centre, int middle, const glm::vec3& color) {
        const float x[] = {-0.032f, -0.016f, 0.0f, 0.016f, 0.032f};
        const int corner[] = {LipR, LipR, LipR, LipL, LipL};
        const float share[] = {1.0f, 0.5f, 0.0f, 0.5f, 1.0f};
        unsigned previous = 0;
        for (int i = 0; i < 5; ++i) {
            const unsigned next = ring(centre + glm::vec3(x[i], 0, -std::abs(x[i]) * 0.15f), {0, 1, 0}, {0, 0, 1},
                                       0.006f, 0.007f, color, 0.0f, {middle, corner[i]}, share[i]);
            if (i) stitch(previous, next);
            previous = next;
        }
    }
};

struct Look {
    glm::vec3 skin, hair, trousers;
    float width;     // build
    float hairDrop;  // how far the hair falls behind the head
};

const Look kLooks[kAvatarCount] = {
    {{0.76f, 0.55f, 0.42f}, {0.07f, 0.05f, 0.04f}, {0.16f, 0.20f, 0.30f}, 1.00f, 0.00f},
    {{0.86f, 0.66f, 0.52f}, {0.25f, 0.14f, 0.07f}, {0.12f, 0.12f, 0.13f}, 0.90f, 0.12f},
    {{0.60f, 0.41f, 0.29f}, {0.03f, 0.03f, 0.03f}, {0.35f, 0.30f, 0.22f}, 1.12f, 0.00f},
    {{0.80f, 0.60f, 0.45f}, {0.13f, 0.08f, 0.05f}, {0.22f, 0.24f, 0.26f}, 0.95f, 0.18f},
};

}  // namespace

SkinnedMesh buildAvatar(int variant) {
    const Look& look = kLooks[((variant % kAvatarCount) + kAvatarCount) % kAvatarCount];
    const float w = look.width;
    const glm::vec3 shirt(1.0f), shoes(0.08f, 0.07f, 0.06f), dark(0.10f, 0.03f, 0.03f), lips(0.62f, 0.27f, 0.25f);
    Builder b;
    const auto at = [](Joint joint) { return restPosition(joint); };

    b.blob(at(Hips) + glm::vec3(0, -0.01f, 0), {0.13f * w, 0.085f, 0.095f * w}, Hips, look.trousers);
    b.tube(at(Hips) + glm::vec3(0, 0.07f, 0), at(Spine), 0.115f * w, 0.12f * w, Hips, Hips, Spine, shirt, 1.0f);
    b.tube(at(Spine), at(Chest), 0.12f * w, 0.15f * w, Spine, Hips, Chest, shirt, 1.0f);
    b.tube(at(Chest), at(Neck) + glm::vec3(0, -0.04f, 0), 0.15f * w, 0.07f * w, Chest, Spine, Neck, shirt, 1.0f);
    b.tube(at(Neck), at(Head) + glm::vec3(0, 0.04f, 0), 0.045f, 0.042f, Neck, Chest, Head, look.skin);

    const struct {
        Joint clavicle, arm, forearm, hand, thigh, shin, foot, toe;
    } sides[] = {{ClavicleL, ArmL, ForearmL, HandL, ThighL, ShinL, FootL, ToeL},
                 {ClavicleR, ArmR, ForearmR, HandR, ThighR, ShinR, FootR, ToeR}};
    for (const auto& s : sides) {
        b.tube(at(s.clavicle), at(s.arm), 0.07f * w, 0.055f * w, s.clavicle, Chest, s.arm, shirt, 1.0f);
        b.tube(at(s.arm), at(s.forearm), 0.05f * w, 0.038f * w, s.arm, s.clavicle, s.forearm, shirt, 1.0f);
        b.tube(at(s.forearm), at(s.hand), 0.036f * w, 0.026f, s.forearm, s.arm, s.hand, look.skin);
        b.blob(at(s.hand) + glm::vec3(0, -0.045f, 0), {0.025f, 0.055f, 0.035f}, s.hand, look.skin);
        b.tube(at(s.thigh), at(s.shin), 0.085f * w, 0.055f * w, s.thigh, Hips, s.shin, look.trousers);
        b.tube(at(s.shin), at(s.foot), 0.055f * w, 0.04f, s.shin, s.thigh, s.foot, look.trousers);
        b.tube(at(s.foot) + glm::vec3(0, -0.02f, 0), at(s.toe), 0.05f, 0.035f, s.foot, s.foot, s.toe, shoes);
        b.blob(at(s.toe) + glm::vec3(0, 0, 0.02f), {0.04f, 0.028f, 0.055f}, s.toe, shoes);
    }

    // Head: the face surface is at z = 0.09, in front of which sit the mouth and the eyes.
    const glm::vec3 head = at(Head) + glm::vec3(0, 0.105f, 0);
    b.blob(head, {0.095f, 0.12f, 0.09f}, Head, look.skin);
    b.blob(head + glm::vec3(0, 0.045f, -0.018f), {0.102f, 0.092f, 0.098f}, Head, look.hair);
    if (look.hairDrop > 0.0f)
        b.blob(head + glm::vec3(0, -0.04f, -0.055f), {0.09f, look.hairDrop, 0.05f}, Head, look.hair);
    for (float x : {-0.033f, 0.033f}) {
        b.blob(head + glm::vec3(x, 0.01f, 0.083f), {0.013f, 0.009f, 0.008f}, Head, {0.95f, 0.95f, 0.95f});
        b.blob(head + glm::vec3(x, 0.01f, 0.090f), {0.006f, 0.006f, 0.004f}, Head, shoes);
    }
    b.blob(head + glm::vec3(0, -0.02f, 0.09f), {0.012f, 0.022f, 0.016f}, Head, look.skin);  // nose

    // Mouth: the lower lip, the chin and the floor of the opening follow the jaw.
    const glm::vec3 mouth = at(LipL) * glm::vec3(0, 1, 1);
    b.blob(mouth + glm::vec3(0, -0.006f, -0.012f), {0.024f, 0.008f, 0.012f}, Jaw, dark);
    b.lip(mouth + glm::vec3(0, 0.005f, 0), Head, lips);
    b.lip(mouth + glm::vec3(0, -0.006f, 0), Jaw, lips);
    b.blob(mouth + glm::vec3(0, -0.028f, -0.026f), {0.034f, 0.016f, 0.028f}, Jaw, look.skin);
    return b.mesh;
}
