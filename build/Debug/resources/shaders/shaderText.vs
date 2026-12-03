#version 330 core
// Vertex shader per le scritte. Preso dal template del corso (shaderText.vs).
// Ogni lettera e' un quadratino: 4 numeri per vertice = posizione (x, y) + coordinate texture.

layout (location = 0) in vec4 vertex; // <vec2 posizione, vec2 coordinate texture>
out vec2 TexCoords;

uniform mat4 projection;  // ortografica grande quanto la finestra (in pixel)

void main()
{
    gl_Position = projection * vec4(vertex.xy, 0.0, 1.0);
    TexCoords = vertex.zw;
}
