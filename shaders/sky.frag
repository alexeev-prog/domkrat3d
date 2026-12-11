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
} ubo;

void main() {
    vec4 world = ubo.invViewProj * vec4(vNdc, 1.0, 1.0);
    vec3 direction = normalize((world.xyz / world.w) - ubo.cameraPos.xyz);

    vec3 zenith = vec3(0.075, 0.045, 0.16);
    vec3 horizon = ubo.fogColor.rgb;
    float height = clamp(direction.y, -1.0, 1.0);
    float gradient = smoothstep(0.0, 0.22, height);
    vec3 color = mix(horizon, zenith, gradient);

    vec3 sunDirection = normalize(-ubo.sunDir.xyz);
    float sunDisc = pow(max(dot(direction, sunDirection), 0.0), 260.0);
    float sunGlow = pow(max(dot(direction, sunDirection), 0.0), 14.0);
    color += ubo.sunColor.rgb * (sunDisc * 1.6 + sunGlow * 0.10);

    color += horizon * (exp(-abs(height) * 18.0) * 0.035);
    outColor = vec4(color, 1.0);
}
