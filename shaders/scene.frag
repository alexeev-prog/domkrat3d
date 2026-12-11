#version 450

layout(location = 0) in vec3 vColor;
layout(location = 1) in vec2 vUv;
layout(location = 2) in float vFog;
layout(location = 3) in float vEmissive;
layout(location = 4) in float vAlpha;
layout(location = 5) in vec2 vAffineUv;
layout(location = 6) in float vAffineW;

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

layout(set = 0, binding = 1) uniform sampler2D atlas;
layout(set = 0, binding = 2) uniform sampler2D atlasLinear;

layout(location = 0) out vec4 outColor;

void main() {
    vec2 affineUv = vAffineUv / max(vAffineW, 0.0001);
    vec2 uv = mix(vUv, affineUv, clamp(ubo.misc2.w, 0.0, 1.0));
    vec4 texel = ubo.skyZenith.w > 0.5 ? texture(atlasLinear, uv) : texture(atlas, uv);

    vec3 color = vColor * texel.rgb;
    color += vColor * vEmissive * 0.35;
    color = mix(color, ubo.fogColor.rgb, clamp(vFog, 0.0, 1.0));
    outColor = vec4(color, texel.a * clamp(vAlpha, 0.0, 1.0));
}
