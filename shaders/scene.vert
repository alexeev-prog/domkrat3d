#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;
layout(location = 3) in vec4 inColor;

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

layout(push_constant) uniform Push {
    mat4 model;
    vec4 tint;
    vec4 params;
} pc;

layout(location = 0) out vec3 vColor;
layout(location = 1) out vec2 vUv;
layout(location = 2) out float vFog;
layout(location = 3) out float vEmissive;
layout(location = 4) out float vAlpha;
layout(location = 5) out vec2 vAffineUv;
layout(location = 6) out float vAffineW;
layout(location = 7) out vec3 vWorld;
layout(location = 8) out vec3 vNormal;
layout(location = 9) flat out float vUnlit;

void main() {
    vec4 world = pc.model * vec4(inPosition, 1.0);
    vec3 normal = normalize(mat3(pc.model) * inNormal);
    vec3 albedo = inColor.rgb * pc.tint.rgb;
    vUnlit = pc.params.y > 0.5 ? 1.0 : 0.0;

    vColor = albedo;
    vEmissive = pc.params.w;
    vAlpha = pc.tint.a;

    vec2 tile = vec2(mod(pc.params.x, 2.0), floor(pc.params.x / 2.0));
    vec2 localUv = inUv * pc.params.z;
    if (pc.params.z > 1.0) {
        localUv = fract(localUv);
    }
    vec2 atlasUv = (localUv + tile) / vec2(2.0, 3.0);
    vUv = atlasUv;

    vWorld = world.xyz;
    vNormal = normal;

    vec4 clip = ubo.viewProj * world;
    if (clip.w > 0.0001) {
        vec2 ndc = clip.xy / clip.w;
        vec2 snapped = floor((ndc * ubo.misc2.xy) + 0.5) / max(ubo.misc2.xy, vec2(1.0));
        clip.xy = mix(ndc, snapped, clamp(ubo.misc2.z, 0.0, 1.0)) * clip.w;
    }
    gl_Position = clip;

    vAffineUv = atlasUv * clip.w;
    vAffineW = clip.w;

    float fogDistance = length(world.xyz - ubo.cameraPos.xyz);
    float fogRange = max(ubo.fogParams.y - ubo.fogParams.x, 0.001);
    vFog = clamp((fogDistance - ubo.fogParams.x) / fogRange, 0.0, 1.0);
}
