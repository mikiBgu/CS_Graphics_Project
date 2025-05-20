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
    // Terrain dimensions
    int width, height, nrChannels;
    
    // Vertex data
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    
    // OpenGL objects
    VertexArray vao;
    VertexBuffer* vbo;
    IndexBuffer* ebo;
    
    // Rendering mode
    bool wireframeMode = false;
    
    // Terrain statistics for drawing
    unsigned int numStrips;
    unsigned int numTrisPerStrip;
    
public:
    // Constructor that takes path to heightmap image
    Dem(const std::string& DemPath);
    
    // Destructor
    ~Dem();
    
    // Render the terrain
    void Draw(Shader& shader) const;
    
    // Toggle wireframe mode
    void SetWireframeMode(bool wireframe) { wireframeMode = wireframe; }
    
    // Get terrain dimensions
    int GetWidth() const { return width; }
    int GetHeight() const { return height; }
};