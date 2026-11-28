#version 330 core
// One triangle that covers the screen; each pixel gets the direction it looks at.
uniform mat4 inverseViewProjection;  // of the view without its translation: the sky never gets closer
out vec3 direction;

void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2) * 2.0 - 1.0;
    vec4 far = inverseViewProjection * vec4(p, 1.0, 1.0);
    direction = far.xyz / far.w;
    gl_Position = vec4(p, 0.0, 1.0);
}
