// Texture.cpp
// Caricamento delle texture con stb_image (slide Part II, Example 9 e 10).

#include "Texture.h"

#include <glad/glad.h>
#include <iostream>
#include "stb_image.h"

unsigned int loadTexture(const std::string& path)
{
    // creo la texture e la "collego" (bind) per poterla configurare
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // wrapping: se si esce dalle coordinate 0-1 l'immagine si ripete
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    // filtering: immagine "morbida" (GL_LINEAR) + mipmap per quando e' piccola
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // le immagini hanno lo zero in alto, OpenGL in basso: le giro (slide "Flipped texture")
    stbi_set_flip_vertically_on_load(true);

    int width, height, nrChannels;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);
    if (data)
    {
        // i png con la trasparenza hanno 4 canali (RGBA), i jpg ne hanno 3 (RGB)
        GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
    {
        std::cout << "ERRORE: non riesco a caricare la texture " << path << std::endl;
    }
    // l'immagine ormai e' dentro la texture: libero la memoria
    stbi_image_free(data);
    return texture;
}
