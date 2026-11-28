#version 330 core
// Screen space ambient occlusion: how much of the hemisphere above each visible point is covered by
// other geometry, judging only from the depth buffer. Works in view space.
uniform sampler2D depthMap;
uniform mat4 projection;
uniform mat4 inverseProjection;
in vec2 uv;
out float occlusion;  // 1: open, 0: buried

const int SAMPLES = 16;
const float RADIUS = 0.45;  // metres

// View space position of one depth pixel, addressed by integers so that neighbours are exactly
// neighbours (with decimal coordinates, rounding drew periodic lines).
vec3 viewPixel(ivec2 pixel) {
    ivec2 size = textureSize(depthMap, 0);
    pixel = clamp(pixel, ivec2(0), size - 1);
    vec2 at = (vec2(pixel) + 0.5) / vec2(size);
    vec4 p = inverseProjection * vec4(vec3(at, texelFetch(depthMap, pixel, 0).r) * 2.0 - 1.0, 1.0);
    return p.xyz / p.w;
}

void main() {
    // The occlusion has half the resolution: this pixel stands for one of a 2 x 2 block of depths.
    ivec2 pixel = min(ivec2(gl_FragCoord.xy) * 2, textureSize(depthMap, 0) - 1);
    if (texelFetch(depthMap, pixel, 0).r >= 1.0) {  // sky
        occlusion = 1.0;
        return;
    }
    vec3 p = viewPixel(pixel);
    // Normal of the surface from the neighbours; of each pair, the one on the same surface.
    vec3 right = viewPixel(pixel + ivec2(2, 0)) - p, left = p - viewPixel(pixel - ivec2(2, 0));
    vec3 up = viewPixel(pixel + ivec2(0, 2)) - p, down = p - viewPixel(pixel - ivec2(0, 2));
    vec3 N = normalize(cross(abs(right.z) < abs(left.z) ? right : left, abs(up.z) < abs(down.z) ? up : down));

    // A different rotation for each pixel of a 4x4 block; the blur afterwards removes the pattern.
    ivec2 cell = ivec2(gl_FragCoord.xy) % 4;
    float turn = float(cell.x * 4 + cell.y) / 16.0 * 6.2831853;
    vec3 helper = abs(N.x) < 0.9 ? vec3(1, 0, 0) : vec3(0, 1, 0);
    vec3 T = normalize(cross(helper, N)), B = cross(N, T);

    float covered = 0.0;
    for (int i = 0; i < SAMPLES; ++i) {
        float t = (float(i) + 0.5) / float(SAMPLES);
        float angle = turn + float(i) * 2.399963;  // golden angle spreads them evenly
        float r = sqrt(t);
        vec3 direction = T * (cos(angle) * r) + B * (sin(angle) * r) + N * sqrt(1.0 - t);
        vec3 probe = p + direction * RADIUS * mix(0.2, 1.0, t);
        vec4 clip = projection * vec4(probe, 1.0);
        vec2 at = clip.xy / clip.w * 0.5 + 0.5;
        if (any(lessThan(at, vec2(0.0))) || any(greaterThan(at, vec2(1.0)))) continue;
        // What is really there, and how it sits relative to the plane of this surface. A point of the
        // same flat wall lies in the plane (height 0) however slanted the wall is seen.
        vec3 found = viewPixel(ivec2(at * vec2(textureSize(depthMap, 0)))) - p;
        float distance2 = dot(found, found);
        float height = dot(found, N) / max(sqrt(distance2), 1e-4);  // sine of its angle over the plane
        float near = 1.0 - smoothstep(0.5 * RADIUS * RADIUS, RADIUS * RADIUS, distance2);  // not far things
        covered += smoothstep(0.08, 0.35, height) * near * step(0.012 - 0.002 * p.z, dot(found, N));
    }
    occlusion = 1.0 - covered / float(SAMPLES);
}
