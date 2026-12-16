#include "Model.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <assimp/material.h>

#include <glad/glad.h>
#include "stb_image.h"

#include <algorithm>
#include <limits>
#include <iostream>

static unsigned int createGLTextureFromData(const unsigned char* data, int width, int height, int nrChannels)
{
    unsigned int textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    GLenum format = GL_RGB;
    if (nrChannels == 1)
        format = GL_RED;
    else if (nrChannels == 4)
        format = GL_RGBA;

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);
    return textureID;
}

static unsigned int loadEmbeddedOrFileTexture(const aiScene* scene, const aiMaterial* material, const std::string& modelDir)
{
    aiString texPath;
    if (material->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) != AI_SUCCESS &&
        material->GetTexture(aiTextureType_BASE_COLOR, 0, &texPath) != AI_SUCCESS)
    {
        return 0;
    }

    // glTF/GLB textures are flipped in UV by aiProcess_FlipUVs, so match OpenGL bottom-left origin
    stbi_set_flip_vertically_on_load(true);

    const aiTexture* embedded = scene->GetEmbeddedTexture(texPath.C_Str());
    if (embedded)
    {
        if (embedded->mHeight == 0)
        {
            int width = 0, height = 0, nrChannels = 0;
            unsigned char* data = stbi_load_from_memory(
                reinterpret_cast<const unsigned char*>(embedded->pcData),
                static_cast<int>(embedded->mWidth),
                &width, &height, &nrChannels, 0
            );
            if (data)
            {
                unsigned int texID = createGLTextureFromData(data, width, height, nrChannels);
                stbi_image_free(data);
                return texID;
            }
        }
        else
        {
            // Uncompressed ARGB8888 aiTexel buffer: convert to RGBA8
            std::vector<unsigned char> rgba(embedded->mWidth * embedded->mHeight * 4);
            for (unsigned int i = 0; i < embedded->mWidth * embedded->mHeight; i++)
            {
                const aiTexel& t = embedded->pcData[i];
                rgba[i * 4 + 0] = t.r;
                rgba[i * 4 + 1] = t.g;
                rgba[i * 4 + 2] = t.b;
                rgba[i * 4 + 3] = t.a;
            }
            return createGLTextureFromData(
                rgba.data(),
                static_cast<int>(embedded->mWidth),
                static_cast<int>(embedded->mHeight),
                4
            );
        }
    }

    std::string rawPath = texPath.C_Str();
    std::string fullPath = modelDir.empty() ? rawPath : (modelDir + "/" + rawPath);

    int width = 0, height = 0, nrChannels = 0;
    unsigned char* data = stbi_load(fullPath.c_str(), &width, &height, &nrChannels, 0);
    if (!data)
    {
        // Fallback: try just the filename inside models/texture/
        size_t slashPos = rawPath.find_last_of("/\\");
        std::string filename = (slashPos == std::string::npos) ? rawPath : rawPath.substr(slashPos + 1);
        std::string fallbackPath = modelDir.empty() ? ("texture/" + filename) : (modelDir + "/texture/" + filename);
        data = stbi_load(fallbackPath.c_str(), &width, &height, &nrChannels, 0);
    }

    if (data)
    {
        unsigned int texID = createGLTextureFromData(data, width, height, nrChannels);
        stbi_image_free(data);
        return texID;
    }

    std::cerr << "Errore caricamento texture modello: " << rawPath << std::endl;
    return 0;
}

bool Model::load(const std::string& path)
{
    clear();

    Assimp::Importer importer;

    const aiScene* scene = importer.ReadFile(
        path,
        aiProcess_Triangulate |
        aiProcess_GenSmoothNormals |
        aiProcess_FlipUVs |
        aiProcess_JoinIdenticalVertices |
        aiProcess_PreTransformVertices
    );

    if (!scene ||
        (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) ||
        !scene->mRootNode ||
        !scene->HasMeshes())
    {
        std::cerr << "Errore caricamento modello: "
                  << importer.GetErrorString()
                  << std::endl;

        return false;
    }

    // Calcolo delle dimensioni complessive del modello
    glm::vec3 minBounds(
        std::numeric_limits<float>::max()
    );

    glm::vec3 maxBounds(
        std::numeric_limits<float>::lowest()
    );

    for (unsigned int i = 0; i < scene->mNumMeshes; i++)
    {
        const aiMesh* mesh = scene->mMeshes[i];

        for (unsigned int j = 0; j < mesh->mNumVertices; j++)
        {
            glm::vec3 position(
                mesh->mVertices[j].x,
                mesh->mVertices[j].y,
                mesh->mVertices[j].z
            );

            minBounds = glm::min(minBounds, position);
            maxBounds = glm::max(maxBounds, position);
        }
    }

    glm::vec3 center = (minBounds + maxBounds) * 0.5f;
    glm::vec3 dimensions = maxBounds - minBounds;

    float maxDimension = (std::max)(
        dimensions.x,
        (std::max)(dimensions.y, dimensions.z)
    );

    if (maxDimension <= 0.0f)
        return false;

    size_t lastSlash = path.find_last_of("/\\");
    std::string modelDir = (lastSlash == std::string::npos) ? "" : path.substr(0, lastSlash);

    // Elaborazione delle singole mesh
    for (unsigned int i = 0; i < scene->mNumMeshes; i++)
    {
        const aiMesh* mesh = scene->mMeshes[i];

        std::vector<float> vertices;

        for (unsigned int j = 0; j < mesh->mNumFaces; j++)
        {
            const aiFace& face = mesh->mFaces[j];

            if (face.mNumIndices != 3)
                continue;

            for (unsigned int k = 0; k < 3; k++)
            {
                unsigned int index = face.mIndices[k];

                glm::vec3 position(
                    mesh->mVertices[index].x,
                    mesh->mVertices[index].y,
                    mesh->mVertices[index].z
                );

                // Centro e normalizzo il modello
                position = (position - center) / maxDimension;

                aiVector3D uv(0.0f, 0.0f, 0.0f);

                if (mesh->HasTextureCoords(0))
                    uv = mesh->mTextureCoords[0][index];

                aiVector3D normal(0.0f, 0.0f, 1.0f);

                if (mesh->HasNormals())
                    normal = mesh->mNormals[index];

                vertices.insert(vertices.end(), {
                    position.x, position.y, position.z,
                    uv.x, uv.y,
                    normal.x, normal.y, normal.z
                });
            }
        }

        if (vertices.empty())
            continue;

        Part part;

        // Recupero colore e texture dal materiale
        if (mesh->mMaterialIndex < scene->mNumMaterials)
        {
            aiMaterial* material =
                scene->mMaterials[mesh->mMaterialIndex];

            aiColor3D color(1.0f, 1.0f, 1.0f);
            aiColor4D baseColor(1.0f, 1.0f, 1.0f, 1.0f);

            if (material->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
            {
                part.color = glm::vec3(color.r, color.g, color.b);
            }
            else if (material->Get(AI_MATKEY_BASE_COLOR, baseColor) == AI_SUCCESS)
            {
                part.color = glm::vec3(baseColor.r, baseColor.g, baseColor.b);
            }

            aiColor3D emissiveColor(0.0f, 0.0f, 0.0f);
            if (material->Get(AI_MATKEY_COLOR_EMISSIVE, emissiveColor) == AI_SUCCESS)
            {
                part.emissive = glm::vec3(emissiveColor.r, emissiveColor.g, emissiveColor.b);
            }

            float opacity = 1.0f;
            if (material->Get(AI_MATKEY_OPACITY, opacity) == AI_SUCCESS && opacity < 0.99f)
            {
                part.alpha = opacity;
            }

            aiString matName;
            if (material->Get(AI_MATKEY_NAME, matName) == AI_SUCCESS &&
                std::string(matName.C_Str()) == "Materiale.001")
            {
                // Guscio esterno in vetro delle boccette di pozione
                part.color = glm::vec3(0.85f, 0.92f, 0.98f);
                part.alpha = 0.28f;
            }

            part.diffuseTexture = loadEmbeddedOrFileTexture(scene, material, modelDir);
            part.hasTexture = (part.diffuseTexture != 0);
        }

        // Caricamento dei vertici sulla GPU
        glGenVertexArrays(1, &part.mesh.VAO);
        glGenBuffers(1, &part.mesh.VBO);

        glBindVertexArray(part.mesh.VAO);
        glBindBuffer(GL_ARRAY_BUFFER, part.mesh.VBO);

        glBufferData(
            GL_ARRAY_BUFFER,
            vertices.size() * sizeof(float),
            vertices.data(),
            GL_STATIC_DRAW
        );

        // Posizione: x, y, z
        glVertexAttribPointer(
            0, 3, GL_FLOAT, GL_FALSE,
            8 * sizeof(float), (void*)0
        );
        glEnableVertexAttribArray(0);

        // Coordinate texture: u, v
        glVertexAttribPointer(
            1, 2, GL_FLOAT, GL_FALSE,
            8 * sizeof(float),
            (void*)(3 * sizeof(float))
        );
        glEnableVertexAttribArray(1);

        // Normali: nx, ny, nz
        glVertexAttribPointer(
            2, 3, GL_FLOAT, GL_FALSE,
            8 * sizeof(float),
            (void*)(5 * sizeof(float))
        );
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);

        part.mesh.count =
            static_cast<int>(vertices.size() / 8);

        part.mesh.useIndices = false;

        parts.push_back(part);
    }

    std::cout << "Modello caricato: " << path
              << " - Mesh: " << parts.size()
              << std::endl;

    return !parts.empty();
}

static void drawModelPart(const Shader& shader, const Mesh& mesh, const glm::vec3& color, const glm::vec3& emissive, float alpha, unsigned int diffuseTexture, bool hasTexture)
{
    shader.setVec3("materialColor", color);
    shader.setVec3("emissiveColor", emissive);
    shader.setFloat("materialAlpha", alpha);
    shader.setBool("hasTexture", hasTexture);
    if (hasTexture)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, diffuseTexture);
        shader.setInt("diffuseMap", 0);
    }
    drawMesh(mesh);
}

void Model::draw(const Shader& shader) const
{
    bool hasTransparent = false;
    for (const Part& part : parts)
    {
        if (part.alpha < 0.99f)
        {
            hasTransparent = true;
            continue;
        }
        drawModelPart(shader, part.mesh, part.color, part.emissive, part.alpha, part.diffuseTexture, part.hasTexture);
    }

    if (hasTransparent)
    {
        glDepthMask(GL_FALSE);
        for (const Part& part : parts)
        {
            if (part.alpha < 0.99f)
                drawModelPart(shader, part.mesh, part.color, part.emissive, part.alpha, part.diffuseTexture, part.hasTexture);
        }
        glDepthMask(GL_TRUE);
    }
}

void Model::clear()
{
    for (const Part& part : parts)
    {
        glDeleteVertexArrays(1, &part.mesh.VAO);
        glDeleteBuffers(1, &part.mesh.VBO);
        if (part.diffuseTexture != 0)
            glDeleteTextures(1, &part.diffuseTexture);
    }

    parts.clear();
}