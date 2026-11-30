#version 330 core

in vec2 vUv;
uniform sampler2D uScene;
out vec4 fragColor;

void main() {
    vec3 c = texture(uScene, vUv).rgb;
    float peak = max(c.r, max(c.g, c.b));
    float k = smoothstep(0.7, 1.4, peak);
    fragColor = vec4(c * k, 1.0);
}
