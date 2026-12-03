#version 330 core
// Fragment shader usato da tutti gli oggetti del gioco.
// Colora ogni pixel con il colore della texture.
// "tint" serve per cambiare un po' il colore da codice :
// con tint = (1,1,1,1) il colore resta quello dell'immagine.

out vec4 FragColor;

in vec2 TexCoord;

uniform sampler2D texture1;
uniform vec4 tint;

void main()
{
    vec4 color = texture(texture1, TexCoord) * tint;
    // i pixel trasparenti dell'immagine non li disegniamo proprio,
    // cosi' si vede lo sfondo dietro (stessa idea dello shader 2DImage del template del corso)
    if (color.a < 0.1)
        discard;
    FragColor = color;
}
