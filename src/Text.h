// Text.h
// Le scritte del gioco (punti, vite, "Game Over"...).
// E' lo stesso sistema del template del corso:
//  - loadFont() usa la libreria FreeType per trasformare ogni lettera del font
//    in una piccola texture (una per lettera) e la salva nella mappa "Characters"
//  - RenderText() disegna una frase lettera per lettera: per ognuna fa un quadratino
//    e ci mette sopra la texture di quella lettera
// Le coordinate sono in pixel della finestra, con (0,0) in basso a sinistra.

#ifndef TEXT_H
#define TEXT_H

#include <map>
#include <string>
#include <glm/glm.hpp>

#include "Shader.h"

// una lettera del font (stessa struct del template: Character.h)
struct Character
{
    unsigned int TextureID;  // texture della lettera
    glm::ivec2   Size;       // grandezza della lettera
    glm::ivec2   Bearing;    // spostamento dalla linea di base
    unsigned int Advance;    // di quanto andare avanti per la lettera successiva
};

// carica le prime 128 lettere (ASCII) del font. Restituisce 0 se va bene, -1 se c'e' un errore
int loadFont(const std::string& fontPath);

// scrive "text" partendo da (x, y) = inizio della riga, "scale" = grandezza, "color" = colore
void RenderText(const Shader& shader, const std::string& text, float x, float y, float scale, glm::vec3 color);

// quanto e' larga una frase in pixel (ci serve per centrare le scritte)
float TextWidth(const std::string& text, float scale);

#endif
