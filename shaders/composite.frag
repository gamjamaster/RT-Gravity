#version 460 core

in  vec2 vTexCoord;
out vec4 fragColor;

uniform sampler2D uScene;
uniform sampler2D uBloom;
uniform float     uBloomStrength;  // e.g. 0.5 - 2.0
uniform float     uExposure;       // tone mapping exposure
uniform float     uVignetteStr;    // vignette strength [0,1]
uniform float     uChrAbStr;       // chromatic aberration strength

// Tone mapping (Reinhard extended)
vec3 toneMap(vec3 hdr, float exposure) {
    hdr *= exposure;
    return hdr / (hdr + vec3(1.0));
}

// Chromatic aberration
vec3 chromaticAberration(sampler2D tex, vec2 uv, float strength) {
    vec2 dir    = uv - 0.5;
    float r     = texture(tex, uv + dir * strength * 0.012).r;
    float g     = texture(tex, uv).g;
    float b     = texture(tex, uv - dir * strength * 0.012).b;
    return vec3(r, g, b);
}

void main() {
    vec3 scene;
    if (uChrAbStr > 0.001)
        scene = chromaticAberration(uScene, vTexCoord, uChrAbStr);
    else
        scene = texture(uScene, vTexCoord).rgb;

    vec3 bloom  = texture(uBloom, vTexCoord).rgb * uBloomStrength;
    vec3 hdr    = scene + bloom;

    // Tone mapping
    vec3 ldr    = toneMap(hdr, uExposure);

    // Gamma correction
    ldr         = pow(clamp(ldr, 0.0, 1.0), vec3(1.0 / 2.2));

    // Vignette
    if (uVignetteStr > 0.001) {
        vec2  uv      = vTexCoord - 0.5;
        float vig     = 1.0 - dot(uv, uv) * uVignetteStr * 3.5;
        vig           = clamp(vig, 0.0, 1.0);
        ldr          *= vig;
    }

    fragColor = vec4(ldr, 1.0);
}
