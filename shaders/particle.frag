#version 460 core

in  vec4  vColor;
in  float vMass;

out vec4 fragColor;

void main() {
    // Soft circular point sprite
    vec2  uv   = gl_PointCoord * 2.0 - 1.0;
    float dist = dot(uv, uv);   // r^2

    if (dist > 1.0) discard;

    // Core brightness falloff
    float core  = exp(-dist * 3.5);
    float glow  = exp(-dist * 1.2) * 0.6;
    float alpha = (core + glow) * vColor.a;

    // HDR-style emissive output (values > 1 allowed for bloom extraction)
    vec3 emissive = vColor.rgb * (1.0 + core * 2.5);

    fragColor = vec4(emissive, alpha);
}
