#version 330 core
// Blinn-Phong in world space with directional, point and spot lights.
#define MAX_LIGHTS 24
#define DIRECTIONAL 0
#define SPOT 2

struct Light {
    int type;
    vec3 position;
    vec3 direction;  // where the light travels
    vec3 color;
    vec3 attenuation;  // constant, linear, quadratic
    float innerCos;
    float outerCos;
};

uniform Light lights[MAX_LIGHTS];
uniform int lightCount;
uniform vec4 eye;  // w = 1: position; w = 0: view direction (orthographic)
uniform sampler2D diffuseMap;
uniform bool textured;
uniform sampler2D normalMap;
uniform bool bumped;       // this surface has a normal map
uniform sampler2DShadow shadowMap;
uniform mat4 sunMatrix;    // world to the sun's clip space
uniform bool shadows;
uniform float opacity;     // multiplies the texture's alpha
uniform float ambient;  // sky light: high by day, low in a blackout
uniform float specularStrength;
uniform vec4 smoke;  // xyz: centre, w: radius (0: no smoke)

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 uv;
in vec3 baseColor;
in vec3 tangentU;
in vec3 tangentV;
out vec4 fragment;

const float SHININESS = 32.0;

// 1: the sun reaches the point, 0: something is in the way. 3x3 percentage closer filtering.
float sunlight(vec3 N, vec3 L) {
    if (!shadows) return 1.0;
    vec4 clip = sunMatrix * vec4(worldPosition, 1.0);
    vec3 p = clip.xyz / clip.w * 0.5 + 0.5;
    if (p.z > 1.0 || any(lessThan(p.xy, vec2(0.0))) || any(greaterThan(p.xy, vec2(1.0)))) return 1.0;
    float bias = max(0.0015 * (1.0 - dot(N, L)), 0.0004);  // avoids a surface shading itself
    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));
    float lit = 0.0;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y) lit += texture(shadowMap, vec3(p.xy + vec2(x, y) * texel, p.z - bias));
    return lit / 9.0;
}

void main() {
    vec3 N = normalize(worldNormal);
    vec3 flatNormal = N;
    if (bumped) {
        vec3 tilt = texture(normalMap, uv).xyz * 2.0 - 1.0;
        // The texture repeats mirrored: on mirrored tiles the slope flips too.
        if (mod(floor(uv.x), 2.0) > 0.5) tilt.x = -tilt.x;
        if (mod(floor(uv.y), 2.0) > 0.5) tilt.y = -tilt.y;
        N = normalize(mat3(normalize(tangentU), normalize(tangentV), N) * tilt);  // TBN
    }
    vec3 V = normalize(eye.xyz - worldPosition * eye.w);
    vec4 texel = textured ? texture(diffuseMap, uv) : vec4(1.0);
    vec3 albedo = baseColor * texel.rgb;
    vec3 result = ambient * albedo;

    for (int i = 0; i < lightCount; ++i) {
        vec3 L;
        float strength = 1.0;
        if (lights[i].type == DIRECTIONAL) {
            L = normalize(-lights[i].direction);
        } else {
            vec3 toLight = lights[i].position - worldPosition;
            float d = length(toLight);
            L = toLight / d;
            vec3 k = lights[i].attenuation;
            strength = 1.0 / (k.x + k.y * d + k.z * d * d);
            if (lights[i].type == SPOT) {
                float theta = dot(-L, normalize(lights[i].direction));
                strength *= clamp((theta - lights[i].outerCos) / (lights[i].innerCos - lights[i].outerCos), 0.0, 1.0);
            }
        }
        float diffuse = max(dot(N, L), 0.0);
        vec3 H = normalize(L + V);  // half vector
        float specular = diffuse > 0.0 ? pow(max(dot(N, H), 0.0), SHININESS) : 0.0;
        if (lights[i].type == DIRECTIONAL) strength *= sunlight(flatNormal, L);
        result += strength * lights[i].color * (diffuse * albedo + specular * specularStrength);
    }
    if (smoke.w > 0.0) {
        // Grey over whatever is inside the cloud, seen from anywhere.
        float amount = 0.6 * (1.0 - smoothstep(0.7 * smoke.w, smoke.w, distance(worldPosition.xz, smoke.xz)));
        // With the eye inside the cloud, visibility also falls with distance.
        if (eye.w > 0.5 && eye.y < 3.2 && distance(eye.xz, smoke.xz) < smoke.w)
            amount = max(amount, 1.0 - exp(-0.25 * distance(eye.xyz, worldPosition)));
        result = mix(result, vec3(0.28, 0.27, 0.26), amount);
    }
    fragment = vec4(result, texel.a * opacity);
}
