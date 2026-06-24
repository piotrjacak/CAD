#version 330 core

in vec2 vUV;

uniform vec3 uColor;
uniform int trimEnabled;
uniform sampler2D trimTex; // mask: r >= 0.5 means visible

out vec4 fragColor;

void main()
{
    if (trimEnabled == 1 && texture(trimTex, vUV).r < 0.5) discard;
    fragColor = vec4(uColor, 1.0);
}