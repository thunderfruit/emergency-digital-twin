#version 330 core
// The scene darkened by the blurred occlusion. Writes the depth back so lines drawn later still hide.
uniform sampler2D colorMap;
uniform sampler2D depthMap;
uniform sampler2D occlusionMap;
in vec2 uv;
out vec4 fragment;

void main() {
    vec2 texel = 1.0 / vec2(textureSize(occlusionMap, 0));
    float open = 0.0;
    for (int x = -2; x < 2; ++x)
        for (int y = -2; y < 2; ++y) open += texture(occlusionMap, uv + (vec2(x, y) + 0.5) * texel).r;
    open /= 16.0;
    fragment = vec4(texture(colorMap, uv).rgb * pow(open, 1.6), 1.0);
    gl_FragDepth = texture(depthMap, uv).r;
}
