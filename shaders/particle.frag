#version 330 core
uniform bool flame;
uniform float light;  // how lit the smoke is
in vec2 corner;
in float age;
in float nearFade;
out vec4 fragment;

void main() {
    float disc = 1.0 - smoothstep(0.2, 1.0, length(corner));
    if (flame) {
        vec3 color = mix(vec3(1.0, 0.78, 0.22), vec3(0.85, 0.18, 0.03), smoothstep(0.0, 0.7, age));
        fragment = vec4(color, disc * (1.0 - age) * 0.6 * nearFade);
    } else {
        fragment = vec4(vec3(0.30, 0.29, 0.28) * light, disc * 0.16 * sin(age * 3.14159) * nearFade);
    }
}
