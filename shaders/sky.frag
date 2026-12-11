#version 450

layout(location = 0) in vec2 vNdc;
layout(location = 0) out vec4 outColor;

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

float hash12(vec2 value) {
    vec3 p3 = fract(vec3(value.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

void main() {
    vec4 world = ubo.invViewProj * vec4(vNdc, 1.0, 1.0);
    vec3 direction = normalize((world.xyz / world.w) - ubo.cameraPos.xyz);

    vec3 zenith = ubo.skyZenith.rgb;
    vec3 horizon = ubo.fogColor.rgb;
    float height = clamp(direction.y, -1.0, 1.0);
    float gradient = smoothstep(0.0, 0.22, height);
    vec3 color = mix(horizon, zenith, gradient);

    vec3 sunDirection = normalize(-ubo.sunDir.xyz);
    float sunDisc = pow(max(dot(direction, sunDirection), 0.0), 260.0);
    float sunGlow = pow(max(dot(direction, sunDirection), 0.0), 14.0);
    color += ubo.sunColor.rgb * (sunDisc * 1.6 + sunGlow * 0.10);

    float cloud_band = sin((height * 34.0) + (sin(direction.x * 5.0 + ubo.misc.y * 0.02) * 2.2)) * 0.5 + 0.5;
    float clouds = smoothstep(0.72, 0.96, cloud_band) * smoothstep(0.02, 0.42, height);
    color = mix(color, horizon * 1.12 + vec3(0.02, 0.01, 0.0), clouds * 0.18);

    color += horizon * (exp(-abs(height) * 18.0) * 0.045);

    vec3 star_cell = floor(direction * 180.0);
    float star = step(0.9975, hash12(star_cell.xy + star_cell.z)) * smoothstep(0.02, 0.25, height);
    color += vec3(0.72, 0.82, 1.0) * star * 0.55;

    outColor = vec4(color, 1.0);
}
