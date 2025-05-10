#pragma once

#include <vector>
#include <string>

#include "VertexArray.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "Shader.h"

class Dem {
private:
    // Heightmap dimensions
    int width, height, nrChannels;
    
    // Vertex and index data
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    
    // OpenGL objects
    VertexArray vao;
    VertexBuffer* vbo;
    IndexBuffer* ebo;
    
    // Height scaling factors
    float yScale = 0.25f;  // Adjust this to control how "tall" the terrain appears
    float yShift = 0.0f;   // Adjust this to control the base height of the terrain

public:
    Dem(const std::string &DemPath);
    void Draw(Shader &shader) const;
    
    // Add debug methods
    void SetWireframeMode(bool enabled) const {
        if (enabled) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        } else {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }
    }
    
    // Getters for terrain dimensions
    int GetWidth() const { return width; }
    int GetHeight() const { return height; }
};