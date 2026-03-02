#version 460 core

in  vec2 vTexCoord;
out vec4 fragColor;

uniform sampler2D uImage;
uniform bool      uHorizontal;

// 9-tap Gaussian weights
const float weight[5] = float[](0.227027, 0.194595, 0.121622, 0.054054, 0.016216);

void main() {
    vec2 texOffset = 1.0 / textureSize(uImage, 0);
    vec3 result    = texture(uImage, vTexCoord).rgb * weight[0];

    if (uHorizontal) {
        for (int i = 1; i < 5; ++i) {
            result += texture(uImage, vTexCoord + vec2(texOffset.x * i, 0.0)).rgb * weight[i];
            result += texture(uImage, vTexCoord - vec2(texOffset.x * i, 0.0)).rgb * weight[i];
        }
    } else {
        for (int i = 1; i < 5; ++i) {
            result += texture(uImage, vTexCoord + vec2(0.0, texOffset.y * i)).rgb * weight[i];
            result += texture(uImage, vTexCoord - vec2(0.0, texOffset.y * i)).rgb * weight[i];
        }
    }

    fragColor = vec4(result, 1.0);
}
