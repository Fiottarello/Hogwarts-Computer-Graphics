// Texture.h
// Funzione per caricare un'immagine e trasformarla in una texture di OpenGL.
// E' lo stesso codice delle slide (Part II, Example 9 e 10) messo in una funzione,
// cosi' per ogni immagine basta una riga: loadTexture(getResource("textures/mago.png"))

#ifndef TEXTURE_H
#define TEXTURE_H

#include <string>

// carica l'immagine dal file e restituisce il numero (ID) della texture.
// Se l'immagine non si trova scrive un errore nel terminale e la texture resta vuota.
unsigned int loadTexture(const std::string& path);

#endif
