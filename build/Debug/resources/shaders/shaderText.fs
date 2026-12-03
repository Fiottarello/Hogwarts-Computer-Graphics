#version 330 core
// Fragment shader per le scritte. Preso dal template del corso (shaderText.fs).
// La texture di ogni lettera ha un solo canale (rosso): dove vale 1 c'e' la lettera,
// dove vale 0 e' trasparente. Lo usiamo come "alpha" e coloriamo con textColor.

in vec2 TexCoords;
out vec4 color;

uniform sampler2D text;
uniform vec3 textColor;

void main()
{
    vec4 sampled = vec4(1.0, 1.0, 1.0, texture(text, TexCoords).r);
    color = vec4(textColor, 1.0) * sampled;
}
