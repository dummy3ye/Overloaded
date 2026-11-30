#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vLocal;

uniform vec3 uColor;
uniform vec3 uCameraPos;
uniform float uTime;
uniform float uStripe;

out vec4 fragColor;

void main() {
    vec3 n = normalize(vNormal);
    vec3 v = normalize(uCameraPos - vWorldPos);
    float ndv = abs(dot(n, v));

    float rim = pow(1.0 - ndv, 3.0);
    float diffuse = 0.45 + 0.55 * ndv;

    // Hazard style stripes along the blade length.
    float stripes = mix(1.0, 0.62 + 0.38 * step(0.5, fract(vLocal.x * 4.0)), uStripe);

    vec3 color = uColor * diffuse * stripes * 1.35;
    color += uColor * rim * 1.8 + vec3(1.0) * rim * 0.25;
    color *= 1.0 + 0.12 * sin(uTime * 6.0 + vWorldPos.y * 0.2);

    // Distant blades dissolve into the black shaft.
    float fog = exp(-length(uCameraPos - vWorldPos) * 0.014);
    fragColor = vec4(color * fog, 1.0);
}
