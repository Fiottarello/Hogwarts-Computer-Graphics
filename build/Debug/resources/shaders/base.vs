#version 330 core
// Vertex shader usato da tutti gli oggetti del gioco.
// Prende la posizione del vertice e la porta sullo schermo con le 3 matrici
// slide Part III.
// Passa al fragment shader le coordinate della texture.

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoord;

uniform mat4 model;       // dove sta l'oggetto, quanto e' ruotato e quanto e' grande
uniform mat4 view;        // dove sta la camera
uniform mat4 projection;  // che tipo di camera 

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    TexCoord = aTexCoord;
}
