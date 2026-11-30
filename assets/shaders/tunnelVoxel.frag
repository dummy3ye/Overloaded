#version 330 core

in vec3 vWorldPos;
in float vAcross;
flat in float vFace;

uniform vec3 uCameraPos;
uniform float uTime;
uniform float uCellSize;
uniform float uColumnsPerFace;
uniform int uLightCount;
uniform vec4 uLightPos[12];    // xyz position, w rotor angle
uniform vec4 uLightColor[12];  // rgb color, w arm count

out vec4 fragColor;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

void main() {
    // Voxel grid on the shaft wall: columns follow the faces, rows follow world height.
    float column = (vFace + vAcross) * uColumnsPerFace;
    float row = vWorldPos.y / uCellSize;
    vec2 cell = vec2(floor(column), floor(row));
    vec2 inCell = vec2(fract(column), fract(row));

    float edge = min(min(inCell.x, 1.0 - inCell.x), min(inCell.y, 1.0 - inCell.y));
    float seam = smoothstep(0.0, 0.09, edge);  // 0 in the gaps between voxels
    float rnd = hash21(cell);
    float voxel = mix(0.55, 1.0, rnd);

    // The shaft itself is black. All color comes from the rotors.
    vec3 color = vec3(0.004, 0.004, 0.006) * (0.6 + rnd);

    float wallAngle = atan(vWorldPos.z, vWorldPos.x);
    vec3 lit = vec3(0.0);
    for (int i = 0; i < 12; i++) {
        if (i >= uLightCount) break;
        vec3 d = vWorldPos - uLightPos[i].xyz;
        float attenuation = 6.0 / (1.0 + dot(d, d) * 0.08);
        // Light sweeps around the wall in step with the blades.
        float sweep = 0.55 + 0.45 * cos(uLightColor[i].w * (wallAngle - uLightPos[i].w));
        lit += uLightColor[i].rgb * attenuation * sweep;
    }
    lit *= voxel * (0.30 + 0.70 * seam);

    // Faint cool headlamp so the nearby wall reads while falling.
    float camDist = length(vWorldPos - uCameraPos);
    lit += vec3(0.45, 0.5, 0.7) * 0.09 * voxel * seam / (1.0 + camDist * camDist * 0.35);

    fragColor = vec4(color + lit * 0.55, 1.0);
}
