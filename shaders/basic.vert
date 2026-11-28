#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec3 color;
uniform vec2 tile;  // metres per texture repetition; 0: stretched over the face
out vec3 worldPosition;
out vec3 worldNormal;
out vec2 uv;
out vec3 baseColor;
out vec3 tangentU;  // world direction in which u grows: for the normal map
out vec3 tangentV;

void main() {
    vec4 world = model * vec4(position, 1.0);
    worldPosition = world.xyz;
    baseColor = color;
    // Normal matrix: keeps normals perpendicular under non-uniform scale.
    worldNormal = mat3(transpose(inverse(model))) * normal;
    gl_Position = projection * view * world;

    // Planar texture coordinates per face, same as boxUv() in scene/Material.h.
    vec3 right = vec3(1.0, 0.0, 0.0), up = vec3(0.0, 0.0, -1.0);
    if (abs(normal.y) < 0.5) {
        up = vec3(0.0, 1.0, 0.0);
        right = cross(up, normal);
    }
    vec3 scale = vec3(length(model[0].xyz), length(model[1].xyz), length(model[2].xyz));
    tangentU = mat3(model) * right;
    tangentV = mat3(model) * up;
    vec2 face = vec2(dot(position, right), dot(position, up));
    vec2 metres = face * vec2(abs(dot(scale, right)), abs(dot(scale, up)));
    uv = vec2(tile.x > 0.0 ? metres.x / tile.x : face.x + 0.5, tile.y > 0.0 ? metres.y / tile.y : face.y + 0.5);
}
