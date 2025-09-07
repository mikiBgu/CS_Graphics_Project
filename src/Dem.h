#pragma once

#include <glad/glad.h>
#include <string>
#include <vector>
#include "VertexArray.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "Shader.h"
#include "VertexBufferLayout.h"
#include <stb/stb_image.h>
#include <iostream>
#include <algorithm>
#include <glm/glm.hpp>

/**
 * @brief Digital Elevation Model (DEM) terrain renderer
 * 
 * This class loads height map images and generates triangle strip meshes
 * for efficient terrain rendering.
 */
class Dem {
private:
    // Height map dimensions
    int width, height, nrChannels;
    
    // Mesh data
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    
    // OpenGL objects
    VertexArray vao;
    VertexBuffer* vbo;
    IndexBuffer* ebo;
    
    // Rendering parameters
    bool wireframeMode = false;
    unsigned int numStrips;
    unsigned int numTrisPerStrip;
    
public:
    /**
     * @brief Construct DEM from height map image
     * 
     * @param demPath Path to height map image file
     * @param textureSize Size parameter for texture (currently unused)
     */
    Dem(const std::string& demPath, int textureSize = 256);
    
    /**
     * @brief Destructor - cleans up OpenGL resources
     */
    ~Dem();
    
    /**
     * @brief Render the terrain mesh
     * 
     * @param shader Shader to use for rendering
     */
    void Draw(Shader& shader) const;
    
    /**
     * @brief Set wireframe rendering mode
     * 
     * @param wireframe True for wireframe, false for solid rendering
     */
    void SetWireframeMode(bool wireframe) { wireframeMode = wireframe; }
    
    /**
     * @brief Get height map width
     */
    int GetWidth() const { return width; }
    
    /**
     * @brief Get height map height
     */
    int GetHeight() const { return height; }
};