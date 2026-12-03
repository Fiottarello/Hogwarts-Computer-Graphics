// Text.cpp
// Codice delle scritte preso dal template del corso (loadFont e RenderText nel suo Main.cpp).
// NON ci sono le lettere accentate (solo le prime 128 lettere ASCII), quindi nelle
// scritte usiamo l'apostrofo al posto dell'accento (es. "Velocita'").

#include "Text.h"

#include <glad/glad.h>
#include <iostream>

#include <ft2build.h>
#include FT_FREETYPE_H

// tutte le lettere caricate, e il VAO/VBO del quadratino usato per disegnarle
static std::map<char, Character> Characters;
static unsigned int VAOText = 0;
static unsigned int VBOText = 0;

int loadFont(const std::string& fontPath)
{
    // avvio la libreria FreeType
    FT_Library ft;
    if (FT_Init_FreeType(&ft))
    {
        std::cout << "ERRORE: non riesco ad avviare FreeType" << std::endl;
        return -1;
    }

    // apro il file del font
    FT_Face face;
    if (FT_New_Face(ft, fontPath.c_str(), 0, &face))
    {
        std::cout << "ERRORE: non riesco a caricare il font " << fontPath << std::endl;
        return -1;
    }
    // grandezza a cui "disegnare" le lettere (poi con scale le ingrandiamo o rimpiccioliamo)
    FT_Set_Pixel_Sizes(face, 0, 48);

    // le texture delle lettere hanno 1 byte per pixel: tolgo il vincolo di allineamento
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // per ognuna delle prime 128 lettere creo una texture
    for (unsigned char c = 0; c < 128; c++)
    {
        if (FT_Load_Char(face, c, FT_LOAD_RENDER))
        {
            std::cout << "ERRORE: non riesco a caricare la lettera " << c << std::endl;
            continue;
        }
        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RED,
                     face->glyph->bitmap.width, face->glyph->bitmap.rows,
                     0, GL_RED, GL_UNSIGNED_BYTE, face->glyph->bitmap.buffer);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        Character character = {
            texture,
            glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
            glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
            static_cast<unsigned int>(face->glyph->advance.x)
        };
        Characters.insert(std::pair<char, Character>(c, character));
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    // il font non serve piu': libero FreeType
    FT_Done_Face(face);
    FT_Done_FreeType(ft);

    // quadratino per le lettere: 6 vertici da 4 numeri, che cambiamo per ogni lettera
    // (GL_DYNAMIC_DRAW perche' i dati cambiano spesso)
    glGenVertexArrays(1, &VAOText);
    glGenBuffers(1, &VBOText);
    glBindVertexArray(VAOText);
    glBindBuffer(GL_ARRAY_BUFFER, VBOText);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    return 0;
}

void RenderText(const Shader& shader, const std::string& text, float x, float y, float scale, glm::vec3 color)
{
    shader.use();
    shader.setVec3("textColor", color);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(VAOText);

    // una lettera alla volta
    for (std::string::const_iterator c = text.begin(); c != text.end(); ++c)
    {
        Character ch = Characters[*c];

        float xpos = x + ch.Bearing.x * scale;
        float ypos = y - (ch.Size.y - ch.Bearing.y) * scale;
        float w = ch.Size.x * scale;
        float h = ch.Size.y * scale;

        // il quadratino di questa lettera
        float vertices[6][4] = {
            { xpos,     ypos + h,   0.0f, 0.0f },
            { xpos,     ypos,       0.0f, 1.0f },
            { xpos + w, ypos,       1.0f, 1.0f },

            { xpos,     ypos + h,   0.0f, 0.0f },
            { xpos + w, ypos,       1.0f, 1.0f },
            { xpos + w, ypos + h,   1.0f, 0.0f }
        };
        // lo spazio (e poche altre lettere) non ha pixel da disegnare: lo saltiamo e andiamo avanti
        if (ch.Size.x > 0 && ch.Size.y > 0)
        {
            glBindTexture(GL_TEXTURE_2D, ch.TextureID);
            glBindBuffer(GL_ARRAY_BUFFER, VBOText);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);   // aggiorno solo i dati
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }

        // vado avanti per la prossima lettera (Advance e' in 1/64 di pixel, >> 6 = diviso 64)
        x += (ch.Advance >> 6) * scale;
    }
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

float TextWidth(const std::string& text, float scale)
{
    float width = 0.0f;
    for (char c : text)
        width += (Characters[c].Advance >> 6) * scale;
    return width;
}
