#version 330 core
// Vertex shader per le immagini 2D (pulsanti, cuori delle vite...).
// Preso dal template del corso (2DImage.vs).
// Ogni vertice ha 4 numeri: posizione (x, y) e coordinate della texture (u, v).

layout (location = 0) in vec4 vertex; // <vec2 posizione, vec2 coordinate texture>

out vec2 TexCoords;

uniform mat4 model;       // dove sta l'immagine e quanto e' grande (in pixel)
uniform mat4 projection;  // ortografica grande quanto la finestra (in pixel)

void main()
{
    TexCoords = vertex.zw;
    gl_Position = projection * model * vec4(vertex.xy, 0.0, 1.0);
}
