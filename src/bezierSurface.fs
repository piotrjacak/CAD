#version 400 core

in vec2 vUV;
out vec4 FragColor;

uniform vec3 uColor;
uniform int trimEnabled;
uniform sampler2D trimTex; // mask: r >= 0.5 means visible

void main()
{
    if (trimEnabled == 1 && texture(trimTex, vUV).r < 0.5) discard;
    FragColor = vec4(uColor, 1.0);
}
