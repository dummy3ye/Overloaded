#version 330 core

in vec4 vColor;
in vec2 vUv;

uniform sampler2D uAtlas;  // distance field for text, white texel for solid quads
uniform float uGlow;       // 0..1 neon halo, only used by text

out vec4 fragColor;

void main() {
    float field = texture(uAtlas, vUv).r;
    // Screen space width of the field keeps the edge one pixel wide at any size.
    float edge = max(fwidth(field), 0.0015);
    float coverage = smoothstep(0.5 - edge, 0.5 + edge, field);
    float halo = smoothstep(0.5 - 0.30, 0.5, field) * uGlow;
    fragColor = vec4(vColor.rgb, vColor.a * max(coverage, halo));
}
