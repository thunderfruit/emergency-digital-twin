#version 330 core
in vec3 lineColor;
out vec4 fragment;

void main() { fragment = vec4(lineColor, 1.0); }
