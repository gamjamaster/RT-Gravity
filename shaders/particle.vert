#version 460 core

// Per-instance attribute (instanced rendering)
layout(location = 0) in vec2  aPos;        // particle world position
layout(location = 1) in vec2  aVel;        // particle velocity (for color)
layout(location = 2) in float aMass;       // particle mass
layout(location = 3) in float aAge;        // particle age [0,1]

uniform mat4  uView;
uniform mat4  uProjection;
uniform float uTimeScale;

out vec4  vColor;
out float vMass;

// HSV -> RGB helper
vec3 hsv2rgb(vec3 c) {
    vec4 K = vec4(1.0, 2.0/3.0, 1.0/3.0, 3.0);
    vec3 p = abs(fract(c.xxx + K.xyz) * 6.0 - K.www);
    return c.z * mix(K.xxx, clamp(p - K.xxx, 0.0, 1.0), c.y);
}

void main() {
    // --- Color logic ---
    float speed      = length(aVel);
    float logMass    = log2(max(aMass, 1.0));

    // Hue: fast -> blue (0.6), slow/heavy -> orange/red (0.05)
    float hue        = mix(0.62, 0.05, clamp(logMass / 8.0, 0.0, 1.0));
    // Shift hue toward blue based on speed
    hue              = mix(hue, 0.55, clamp(speed / 200.0, 0.0, 0.7));

    float sat        = 0.85;
    float val        = mix(0.6, 1.0, clamp(speed / 150.0, 0.0, 1.0));

    // Black hole: very heavy = deep purple glow
    if (logMass > 10.0) {
        hue = 0.78;
        sat = 1.0;
        val = 1.0;
    }

    vec3 rgb  = hsv2rgb(vec3(hue, sat, val));
    float alpha = clamp(0.4 + speed / 200.0, 0.4, 1.0);
    vColor    = vec4(rgb, alpha);
    vMass     = aMass;

    // --- Point size ---
    float ptSize = clamp(logMass * 1.5 + 1.5, 1.5, 32.0);
    if (logMass > 10.0) ptSize = clamp(logMass * 3.0, 20.0, 64.0); // black holes bigger
    gl_PointSize = ptSize;

    gl_Position = uProjection * uView * vec4(aPos, 0.0, 1.0);
}
