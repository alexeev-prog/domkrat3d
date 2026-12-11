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

void main() {
    vec4 world = pc.model * vec4(inPosition, 1.0);
    vec3 normal = normalize(mat3(pc.model) * inNormal);
    vec3 albedo = inColor.rgb * pc.tint.rgb;
    bool unlit = pc.params.y > 0.5;

    vec3 lit = ubo.ambient.rgb;
    lit += ubo.sunColor.rgb * ubo.sunColor.a * max(dot(normal, -normalize(ubo.sunDir.xyz)), 0.0);

    int lightCount = int(ubo.misc.x + 0.5);
    for (int index = 0; index < 8; ++index) {
        if (index >= lightCount) {
            break;
        }
        vec3 toLight = ubo.lights[index].xyz - world.xyz;
        float distanceToLight = length(toLight);
        float radius = max(ubo.lights[index].w, 0.001);
        float attenuation = clamp(1.0 - (distanceToLight / radius), 0.0, 1.0);
        attenuation *= attenuation;
        float lambert = max(dot(normal, toLight / max(distanceToLight, 0.001)), 0.0);
        lit += ubo.lightColors[index].rgb * ubo.lightColors[index].a * attenuation * lambert;
    }

    vColor = unlit ? albedo : albedo * lit;
    vEmissive = pc.params.w;
    vAlpha = pc.tint.a;

    vec2 tile = vec2(mod(pc.params.x, 2.0), floor(pc.params.x / 2.0));
    vec2 localUv = inUv * pc.params.z;
    if (pc.params.z > 1.0) {
        localUv = fract(localUv);
    }
    vec2 atlasUv = (localUv + tile) / vec2(2.0, 3.0);
    vUv = atlasUv;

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
