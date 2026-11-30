#version 330 core

in vec2 vUv;
uniform sampler2D uImage;
uniform vec2 uDirection;  // one texel step along the blur axis
out vec4 fragColor;

const float weights[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);

void main() {
    vec3 result = texture(uImage, vUv).rgb * weights[0];
    for (int i = 1; i < 5; i++) {
        vec2 offset = uDirection * float(i);
        result += texture(uImage, vUv + offset).rgb * weights[i];
        result += texture(uImage, vUv - offset).rgb * weights[i];
    }
    fragColor = vec4(result, 1.0);
}
