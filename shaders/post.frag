#version 450

layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D sceneTexture;

layout(push_constant) uniform Push {
    vec4 params0;
    vec4 params1;
    vec4 params2;
    vec4 params3;
} pc;

float hash12(vec2 value) {
    vec3 p3 = fract(vec3(value.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float bayer4(vec2 pixel) {
    const float matrix[16] = {
        0.0, 8.0, 2.0, 10.0,
        12.0, 4.0, 14.0, 6.0,
        3.0, 11.0, 1.0, 9.0,
        15.0, 7.0, 13.0, 5.0
    };
    int x = int(mod(pixel.x, 4.0));
    int y = int(mod(pixel.y, 4.0));
    return (matrix[y * 4 + x] + 0.5) / 16.0 - 0.5;
}

void main() {
    vec2 resolution = max(pc.params3.xy, vec2(1.0));
    vec2 uv = vUv;

    vec2 centered = uv - 0.5;
    uv = 0.5 + centered * (1.0 + pc.params1.y * dot(centered, centered) * 4.0);
    uv = clamp(uv, vec2(0.0), vec2(1.0));

    vec2 chroma = (centered + vec2(0.0001)) * pc.params1.x * 0.0016;
    vec3 color;
    color.r = texture(sceneTexture, uv + chroma).r;
    color.g = texture(sceneTexture, uv).g;
    color.b = texture(sceneTexture, uv - chroma).b;

    vec2 texel = 1.0 / resolution;
    vec3 bleed = vec3(0.0);
    bleed += texture(sceneTexture, uv + vec2(texel.x, 0.0)).rgb;
    bleed += texture(sceneTexture, uv - vec2(texel.x, 0.0)).rgb;
    bleed += texture(sceneTexture, uv + vec2(0.0, texel.y)).rgb;
    bleed += texture(sceneTexture, uv - vec2(0.0, texel.y)).rgb;
    bleed *= 0.25;
    color += max(bleed - vec3(0.55), vec3(0.0)) * pc.params1.z;

    color *= 1.0 - pc.params0.z * (0.5 + 0.5 * sin(uv.y * resolution.y * 3.14159265));
    color *= max(1.0 - pc.params0.w * pow(length(centered) * 1.35, 2.0), 0.0);

    float grain = hash12(floor(uv * resolution) + floor(pc.params0.x * 24.0)) - 0.5;
    color += grain * pc.params0.y;

    color *= pc.params2.x;
    color = mix(color, vec3(1.0), clamp(pc.params1.w, 0.0, 1.0));
    color = mix(color, vec3(0.0), clamp(pc.params2.y, 0.0, 1.0));

    float steps = max(pc.params2.z, 2.0) - 1.0;
    if (pc.params2.w > 0.5) {
        float dither = bayer4(floor(uv * resolution));
        color = floor((color * steps) + dither + 0.5) / steps;
    } else {
        color = floor(color * steps + 0.5) / steps;
    }

    outColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
