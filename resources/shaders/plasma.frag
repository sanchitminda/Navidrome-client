#version 440

// plasma.frag — classic plasma scrolling pattern, reactive to mid/treble.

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

void main() {
    vec2 p = qt_TexCoord0 * 4.0 - 2.0;
    float t = ubuf.time;
    float v = sin(p.x * 3.0 + t)
             + sin(p.y * 3.0 + t * 1.3)
             + sin((p.x + p.y) * 2.0 + t * 0.7)
             + sin(length(p) * (4.0 + ubuf.bass * 8.0) - t);
    v = (v + 4.0) / 8.0;
    vec3 col = mix(ubuf.colorSecondary.rgb, ubuf.colorPrimary.rgb,
                   v + ubuf.mid * 0.4);
    col *= 0.7 + ubuf.treble * 0.6;
    fragColor = vec4(col, 1.0) * ubuf.qt_Opacity;
}
