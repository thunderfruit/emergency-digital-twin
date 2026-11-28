#version 330 core
// Fire and smoke without any vertex data: particle i is a function of its number and the time.
uniform mat4 view;
uniform mat4 projection;
uniform vec3 centre;
uniform float radius;  // of the smoke
uniform float time;
uniform bool flame;
out vec2 corner;
out float age;  // 0 born, 1 gone
out float nearFade;  // thins out what is right in front of the eye

float hash(float n) { return fract(sin(n * 78.233) * 43758.5453); }

void main() {
    int particle = gl_VertexID / 6;
    float n = float(particle);
    const vec2 corners[6] = vec2[](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1));
    corner = corners[gl_VertexID % 6];

    float life = flame ? 0.5 + 0.7 * hash(n + 1.0) : 4.0 + 4.0 * hash(n + 1.0);
    age = fract(time / life + hash(n + 2.0));
    float angle = hash(n + 3.0) * 6.2831853;
    float spread = sqrt(hash(n + 4.0)) * (flame ? 0.9 * (1.0 - 0.6 * age) : radius * mix(0.15, 0.85, age));
    float height = flame ? age * (0.8 + 1.4 * hash(n + 5.0)) : 0.4 + age * 2.6 * (0.5 + hash(n + 5.0));
    float sway = sin(time * (flame ? 7.0 : 0.8) + n) * (flame ? 0.08 : 0.25) * age;
    vec3 position = centre + vec3(cos(angle) * spread + sway, height, sin(angle) * spread);
    float size = flame ? 0.32 * (1.0 - 0.7 * age) : 0.35 + 0.9 * age;

    vec4 inView = view * vec4(position, 1.0);
    nearFade = smoothstep(0.5, 3.0, -inView.z);
    inView.xy += corner * size;  // a square that always faces the camera
    gl_Position = projection * inView;
}
