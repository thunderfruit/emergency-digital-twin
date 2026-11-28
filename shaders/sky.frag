#version 330 core
// Procedural overcast sky of Trujillo, a skyline of trees at the horizon and ground below it:
// the third floor is surrounded by the campus, which is not modelled.
uniform float day;  // 1: sun on, 0: night
in vec3 direction;
out vec4 fragment;

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}

float fbm(vec2 p) {  // layers of noise, each finer and weaker
    float sum = 0.0, amplitude = 0.5;
    for (int i = 0; i < 5; ++i) {
        sum += amplitude * noise(p);
        p *= 2.03;
        amplitude *= 0.5;
    }
    return sum;
}

void main() {
    vec3 d = normalize(direction);
    // Clouds on a flat layer overhead: dividing by the height squeezes them towards the horizon.
    float clouds = fbm(d.xz / (d.y + 0.18) * 1.6);
    vec3 sky = mix(vec3(0.80, 0.83, 0.84), vec3(0.42, 0.56, 0.72), smoothstep(0.0, 0.7, d.y));
    sky = mix(sky, vec3(0.93, 0.94, 0.95), smoothstep(0.38, 0.72, clouds));
    sky = mix(sky, vec3(0.55, 0.59, 0.65), smoothstep(0.62, 0.85, clouds) * 0.5);

    // Skyline: noise around the circle (cos and sin, so it meets itself without a seam).
    vec2 around = normalize(d.xz + vec2(1e-5)) * 14.0;
    float treeline = 0.005 + 0.075 * fbm(around) + 0.02 * fbm(around * 5.0);
    float leaves = fbm(d.xz * 90.0 + d.y * 140.0);
    vec3 trees = mix(vec3(0.10, 0.17, 0.09), vec3(0.28, 0.38, 0.19), leaves);
    trees = mix(trees, vec3(0.72, 0.22, 0.12), step(0.66, fbm(around * 2.3 + d.y * 30.0)) * step(0.5, leaves));  // flamboyanes
    vec3 ground = mix(vec3(0.24, 0.29, 0.19), vec3(0.42, 0.40, 0.33), fbm(d.xz / max(-d.y, 0.05) * 2.0));
    vec3 land = mix(trees, ground, smoothstep(0.02, 0.14, -d.y));
    land = mix(land, sky, 0.18 * (1.0 - smoothstep(0.0, 0.1, abs(d.y))));  // haze

    vec3 color = mix(land, sky, smoothstep(treeline - 0.004, treeline + 0.004, d.y));
    fragment = vec4(mix(color * vec3(0.07, 0.09, 0.14), color, day), 1.0);
}
