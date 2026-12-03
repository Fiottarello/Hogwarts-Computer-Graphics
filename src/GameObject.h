// GameObject.h
// Un "oggetto del gioco": il mago, una pluffa, un bolide, un incantesimo...
// Qui teniamo SEPARATI:
//  - i DATI che usa la logica del gioco (posizione, velocita', se e' vivo, grandezza per le collisioni)
//  - l'ASPETTO (che forma usare e che texture metterci sopra)
// Cosi' quando metteremo i modelli 3D fatti in Blender cambieremo solo l'aspetto,
// e la logica del gioco restera' uguale.

#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#include <glm/glm.hpp>
#include "Mesh.h"

struct GameObject
{
    // --- dati per la logica ---
    glm::vec3 position = glm::vec3(0.0f);   // dove si trova (x, y) + z per decidere cosa sta davanti
    glm::vec2 velocity = glm::vec2(0.0f);   // di quanto si sposta ogni secondo
    glm::vec2 hitSize = glm::vec2(1.0f);    // larghezza e altezza del rettangolo usato per le collisioni
    bool alive = true;                      // false = va tolto dal gioco
    int type = 0;                           // che oggetto e' (vedi ItemType in Game.h)
    float age = 0.0f;                       // da quanti secondi esiste (serve per lo zig-zag del boccino)
    float startX = 0.0f;                    // x da cui e' partito (il boccino oscilla attorno a questa)

    // --- aspetto ---
    glm::vec3 size = glm::vec3(1.0f);       // grandezza su x, y, z (scale)
    float angle = 0.0f;                     // rotazione in gradi
    float spin = 0.0f;                      // di quanti gradi ruota ogni secondo
    glm::vec3 rotationAxis = glm::vec3(0.0f, 0.0f, 1.0f);   // attorno a quale asse ruota
    const Mesh* mesh = nullptr;             // la forma (quadrato o cubo)
    unsigned int texture = 0;               // l'immagine da metterci sopra
};

#endif
