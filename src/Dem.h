#pragma once

#include <glad/glad.h>
#include <string>
#include <vector>
#include "VertexArray.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "Shader.h"

class Dem {
private:
    int width, height, nrChannels;
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    
    VertexArray vao;
    VertexBuffer* vbo;
    IndexBuffer* ebo;
    
    bool wireframeMode = false;
    unsigned int numStrips;
    unsigned int numTrisPerStrip;
    
public:
    Dem(const std::string& DemPath, int textureSize = 256);
    ~Dem();
    
    void Draw(Shader& shader) const;
    void SetWireframeMode(bool wireframe) { wireframeMode = wireframe; }
    
    int GetWidth() const { return width; }
    int GetHeight() const { return height; }
};