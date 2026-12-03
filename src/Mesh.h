// Mesh.h
// Le "forme" che usiamo per disegnare gli oggetti del gioco.
// Per ora ne servono solo due:
//  - il QUADRATO (per sfondo, mago, scudo, incantesimi: ci mettiamo sopra un'immagine)
//  - il CUBO (per gli oggetti che cadono: pluffa, boccino, bolide, pozioni)
// Ogni forma ha il suo VAO/VBO (slide Part I): i vertici vengono mandati alla scheda video
// UNA volta sola all'inizio, poi per disegnare basta fare il bind del VAO.
// Ogni vertice ha: posizione (x, y, z) + coordinate texture (u, v).

#ifndef MESH_H
#define MESH_H

struct Mesh
{
    unsigned int VAO = 0;
    unsigned int VBO = 0;
    unsigned int EBO = 0;     // usato solo dal quadrato (disegno con gli indici)
    int count = 0;            // quanti vertici (o indici) disegnare
    bool useIndices = false;  // true = glDrawElements, false = glDrawArrays
};

// quadrato 1x1 centrato in (0,0): 4 vertici + 6 indici (come l'Example 4 / 9)
Mesh createQuad();

// cubo 1x1x1 centrato in (0,0,0): 36 vertici (come l'Example 14)
Mesh createCube();

// disegna la forma (lo shader e la texture devono essere gia' attivi)
void drawMesh(const Mesh& mesh);

#endif
