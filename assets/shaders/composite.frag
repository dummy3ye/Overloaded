#version 330 core

in vec2 vUv;

uniform sampler2D uScene;
uniform sampler2D uBloom;
uniform float uTime;
uniform float uSpeed;
uniform float uFlash;
uniform float uAspect;

out vec4 fragColor;

float hash11(float x) { return fract(sin(x * 127.1) * 43758.5453); }

vec3 aces(vec3 x) {
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main() {
    vec2 c = vUv - 0.5;
    float r = length(c);

    // Chromatic aberration grows toward the edges and with speed.
    vec2 shift = c * (0.003 + 0.016 * uSpeed) * r * 2.0;
    vec3 scene;
    scene.r = texture(uScene, vUv + shift).r;
    scene.g = texture(uScene, vUv).g;
    scene.b = texture(uScene, vUv - shift).b;

    vec3 color = scene + texture(uBloom, vUv).rgb * 0.9;

    // Radial speed lines.
    vec2 p = c * vec2(uAspect, 1.0);
    float rr = length(p);
    float angle = atan(p.y, p.x) + 3.14159265;
    float sectors = 90.0;
    float sector = angle / 6.2831853 * sectors;
    float id = floor(sector);
    float h = hash11(id);
    float lineOn = step(0.78, h);
    float lineMask = smoothstep(0.20, 0.06, abs(fract(sector) - 0.5));
    float dashes = smoothstep(0.25, 0.9, fract(rr * 3.0 - uTime * (5.0 + 9.0 * uSpeed) + h * 10.0));
    float radial = smoothstep(0.30, 0.80, rr);
    float streak = lineOn * lineMask * dashes * radial * uSpeed;
    color += vec3(0.9, 0.95, 1.0) * streak * 0.8;

    color *= 1.0 - 0.55 * smoothstep(0.35, 0.95, r * 1.4);

    // Death flash.
    color = mix(color, vec3(1.2, 0.1, 0.12), uFlash * 0.6) + vec3(uFlash * 0.25);

    color = aces(color);
    color = pow(color, vec3(1.0 / 2.2));
    fragColor = vec4(color, 1.0);
}
