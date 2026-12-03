#version 330 core
// Fragment shader per le immagini 2D. Preso dal template del corso (2DImage.fs).
// I pixel quasi trasparenti non vengono disegnati (discard).
// spriteColor permette di cambiare un po' il colore (bianco = colore originale).

in vec2 TexCoords;
out vec4 color;

uniform sampler2D image;
uniform vec3 spriteColor;

void main()
{
    vec4 texColor = texture(image, TexCoords);
    if (texColor.a < 0.1)
        discard;
    color = vec4(spriteColor, 1.0) * texColor;
}
