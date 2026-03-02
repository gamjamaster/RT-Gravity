#version 460 core

in  vec2 vTexCoord;
out vec4 fragColor;

uniform sampler2D uCurrent;   // current frame
uniform sampler2D uPrevious;  // previous frame (accumulated)
uniform float     uBlurAlpha; // how much history to keep [0.7 - 0.95]

void main() {
    vec4 cur  = texture(uCurrent,  vTexCoord);
    vec4 prev = texture(uPrevious, vTexCoord);
    // Blend: keep most of previous frame, add current
    fragColor = mix(cur, prev, uBlurAlpha);
}
