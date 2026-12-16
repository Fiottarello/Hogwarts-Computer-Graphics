#ifndef MODEL_H
#define MODEL_H

#include <string>
#include <vector>
#include <glm/glm.hpp>

#include "Mesh.h"
#include "Shader.h"

class Model
{
public:
    bool load(const std::string& path);
    void draw(const Shader& shader) const;
    void clear();

    bool isLoaded() const
    {
        return !parts.empty();
    }

private:
    struct Part
    {
        Mesh mesh;
        glm::vec3 color = glm::vec3(1.0f);
        glm::vec3 emissive = glm::vec3(0.0f);
        float alpha = 1.0f;
        unsigned int diffuseTexture = 0;
        bool hasTexture = false;
    };

    std::vector<Part> parts;
};

#endif