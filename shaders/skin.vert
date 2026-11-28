#version 330 core
// Linear blend skinning with two joints per vertex; same lighting as the building (basic.frag).
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 vertexColor;
layout(location = 3) in float tint;
layout(location = 4) in ivec2 joint;
layout(location = 5) in vec2 weight;

uniform mat4 bones[24];  // kJoints in animation/Skeleton.h
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec3 color;  // shirt: the agent's state

out vec3 worldPosition;
out vec3 worldNormal;
out vec3 baseColor;
out vec2 uv;
out vec3 tangentU;  // avatars have no normal map
out vec3 tangentV;

void main() {
    mat4 skin = model * (bones[joint.x] * weight.x + bones[joint.y] * weight.y);
    vec4 world = skin * vec4(position, 1.0);
    worldPosition = world.xyz;
    worldNormal = mat3(transpose(inverse(skin))) * normal;
    baseColor = mix(vertexColor, color * vertexColor, tint);
    uv = vec2(0.0);
    tangentU = vec3(0.0);
    tangentV = vec3(0.0);
    gl_Position = projection * view * world;
}
