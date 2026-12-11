#version 450

layout(location = 0) in vec2 inPosition;
layout(location = 1) in vec2 inUv;
layout(location = 2) in vec4 inColor;

layout(set = 0, binding = 0, std140) uniform SceneUbo {
    mat4 viewProj;
    mat4 invViewProj;
    vec4 cameraPos;
    vec4 fogColor;
    vec4 fogParams;
    vec4 ambient;
    vec4 sunDir;
    vec4 sunColor;
    vec4 lights[8];
    vec4 lightColors[8];
    vec4 misc;
    vec4 misc2;
    vec4 skyZenith;
} ubo;

layout(location = 0) out vec2 vUv;
layout(location = 1) out vec4 vColor;

void main() {
    vec2 resolution = max(ubo.misc.zw, vec2(1.0));
    vec2 ndc = (inPosition / resolution) * 2.0 - 1.0;
    gl_Position = vec4(ndc, 0.0, 1.0);
    vUv = inUv;
    vColor = inColor;
}
