// SpriteRenderer.h
// Disegna immagini 2D "piatte" sopra al gioco (pulsanti, cuori delle vite...).
// E' la stessa classe del template del corso: un quadrato fatto una volta sola (VAO)
// che viene spostato, ruotato e scalato con la matrice model per ogni immagine.
// Le misure sono in pixel della finestra: (0,0) e' in basso a sinistra.

#ifndef SPRITERENDERER_H
#define SPRITERENDERER_H

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "Shader.h"

class SpriteRenderer
{
public:
    // prepara il quadrato (va chiamata una volta, dopo aver caricato lo shader 2DImage)
    void init(const Shader& spriteShader);

    // disegna la texture con l'angolo in basso a sinistra in "position", grande "size"
    void DrawSprite(unsigned int texture, glm::vec2 position,
                    glm::vec2 size = glm::vec2(10.0f, 10.0f), float rotate = 0.0f,
                    glm::vec3 color = glm::vec3(1.0f));

private:
    Shader shader;
    unsigned int quadVAO = 0;
};

#endif
