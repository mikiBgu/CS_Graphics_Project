#pragma once

#include <glad/glad.h>
#include <string>
#include <vector>
#include "VertexArray.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "Shader.h"
#include "Texture.h"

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
    
    // Textures
    // std::vector<Texture*> textures;
    // int textureSize; // Size of each texture tile
    
    // Rendering mode
    bool wireframeMode = false;
    
    // Terrain statistics for drawing
    unsigned int numStrips;
    unsigned int numTrisPerStrip;
    
public:
    // Constructor that takes path to heightmap image
    Dem(const std::string& DemPath, int textureSize = 256);
    
    // Destructor
    ~Dem();
    
    // Render the terrain
    void Draw(Shader& shader) const;
    
    // Toggle wireframe mode
    void SetWireframeMode(bool wireframe) { wireframeMode = wireframe; }
    
    // Get terrain dimensions
    int GetWidth() const { return width; }
    int GetHeight() const { return height; }
    
    // Get texture at position
    Texture* GetTextureAt(int x, int y) const;
};