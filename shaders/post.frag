#version 450

layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D sceneTexture;

layout(push_constant) uniform Push {
    vec4 params0;
    vec4 params1;
    vec4 params2;
    vec4 params3;
    vec4 params4;
    vec4 params5;
    vec4 params6;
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

vec3 tone_map_aces(vec3 color) {
    return clamp((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14), 0.0, 1.0);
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
    vec3 north = texture(sceneTexture, uv + vec2(0.0, texel.y)).rgb;
    vec3 south = texture(sceneTexture, uv - vec2(0.0, texel.y)).rgb;
    vec3 east = texture(sceneTexture, uv + vec2(texel.x, 0.0)).rgb;
    vec3 west = texture(sceneTexture, uv - vec2(texel.x, 0.0)).rgb;

    if (pc.params5.y > 0.5) {
        float luma_m = dot(color, vec3(0.299, 0.587, 0.114));
        float luma_n = dot(north, vec3(0.299, 0.587, 0.114));
        float luma_s = dot(south, vec3(0.299, 0.587, 0.114));
        float luma_e = dot(east, vec3(0.299, 0.587, 0.114));
        float luma_w = dot(west, vec3(0.299, 0.587, 0.114));
        float luma_min = min(luma_m, min(min(luma_n, luma_s), min(luma_e, luma_w)));
        float luma_max = max(luma_m, max(max(luma_n, luma_s), max(luma_e, luma_w)));
        if (luma_max - luma_min > max(0.0312, luma_max * 0.125)) {
            vec3 blur = (north + south + east + west) * 0.25;
            color = mix(color, blur, clamp(pc.params5.y, 0.0, 1.0));
        }
    }

    if (pc.params4.z > 0.001) {
        vec3 blur = (north + south + east + west) * 0.25;
        color += (color - blur) * pc.params4.z;
    }

    vec3 bleed = (north + south + east + west) * 0.25;
    color += max(bleed - vec3(0.55), vec3(0.0)) * pc.params1.z;

    color *= 1.0 - pc.params0.z * (0.5 + 0.5 * sin(uv.y * resolution.y * 3.14159265));
    color *= max(1.0 - pc.params0.w * pow(length(centered) * 1.35, 2.0), 0.0);

    float grain = hash12(floor(uv * resolution) + floor(pc.params0.x * 24.0)) - 0.5;
    color += grain * pc.params0.y;

    color *= pc.params2.x;
    if (pc.params5.x > 0.5) {
        color = tone_map_aces(color);
    }

    float luma = dot(color, vec3(0.299, 0.587, 0.114));
    color = mix(vec3(luma), color, clamp(pc.params4.x, 0.0, 2.0));
    color = (color - 0.5) * clamp(pc.params4.y, 0.5, 2.0) + 0.5;
    color *= max(pc.params6.rgb, vec3(0.0));

    color = mix(color, vec3(1.0), clamp(pc.params1.w, 0.0, 1.0));
    color = mix(color, vec3(0.0), clamp(pc.params2.y, 0.0, 1.0));

    float steps = max(pc.params2.z, 2.0) - 1.0;
    if (pc.params2.w > 0.5) {
        float dither = bayer4(floor(uv * resolution));
        color = floor((color * steps) + dither + 0.5) / steps;
    } else {
        color = floor(color * steps + 0.5) / steps;
    }

    float bar = clamp(pc.params4.w, 0.0, 0.3) * 0.5;
    if (vUv.y < bar || vUv.y > 1.0 - bar) {
        color = vec3(0.0);
    }

    outColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
