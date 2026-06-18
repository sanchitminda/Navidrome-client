#version 440

// nebula.frag — billowing color field reacting to bass + treble energies.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4  qt_Matrix;
    float qt_Opacity;
    float bass;
    float mid;
    float treble;
    float rms;
    float time;
    vec4  colorPrimary;
    vec4  colorSecondary;
} ubuf;

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(a, b, u.x) + (c - a) * u.y * (1.0 - u.x) + (d - b) * u.x * u.y;
}

void main() {
    vec2 uv = qt_TexCoord0 * 2.0 - 1.0;
    float t = ubuf.time + ubuf.bass * 4.0;
    vec2 p  = uv * (1.5 + ubuf.rms * 2.0);
    float n = noise(p + vec2(t * 0.5, t * 0.3));
    float n2 = noise(p * 2.5 - vec2(t * 0.2, -t * 0.1));
    float v = smoothstep(0.2, 0.95, n * 0.65 + n2 * 0.35);
    vec3 col = mix(ubuf.colorSecondary.rgb, ubuf.colorPrimary.rgb,
                   v + ubuf.treble * 0.5);
    col *= 0.6 + ubuf.bass * 1.4;
    fragColor = vec4(col, 1.0) * ubuf.qt_Opacity;
}
