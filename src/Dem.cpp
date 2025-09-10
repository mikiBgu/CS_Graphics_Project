#include "Dem.h"
#include "VertexBufferLayout.h"
#include <stb/stb_image.h>
#include <iostream>
#include <algorithm>
#include <glm/glm.hpp>

// ============================================================================
// CONSTANTS
// ============================================================================
namespace {


    constexpr int RESOLUTION_FACTOR = 3;       // Vertex decimation factor
    constexpr float HEIGHT_SCALE =  1.0f; // Height scaling factor //128.0f / 256.0f;
    constexpr float HEIGHT_OFFSET = 32.0f;     // Height offset





    constexpr float TERRAIN_SIZE = 2048.0f;    // Total terrain size
    constexpr float TERRAIN_HALF_SIZE = 1024.0f; // Half terrain size
}

// ============================================================================
// CONSTRUCTOR
// ============================================================================
Dem::Dem(const std::string& demPath, int textureSize) {
    // Load height map image
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(demPath.c_str(), &width, &height, &nrChannels, 0);
    
    if (!data) {
        std::cerr << "Failed to load height map: " << demPath << std::endl;
        return;
    }
    
    std::cout << "Using resolution factor: " << RESOLUTION_FACTOR << std::endl;
    std::cout << "Loaded heightmap of size: " << height << " x " << width << std::endl;
    
    // Clear mesh data
    vertices.clear();
    indices.clear();
    
    // Calculate grid dimensions
    int vertexRows = (height - 1) / RESOLUTION_FACTOR + 1;
    int vertexCols = (width - 1) / RESOLUTION_FACTOR + 1;
    
    // Generate vertices with proper bounds checking
    for (int vertexRow = 0; vertexRow < vertexRows; ++vertexRow) {
        for (int vertexCol = 0; vertexCol < vertexCols; ++vertexCol) {
            // Calculate actual pixel coordinates
            int pixelRow = std::min(vertexRow * RESOLUTION_FACTOR, height - 1);
            int pixelCol = std::min(vertexCol * RESOLUTION_FACTOR, width - 1);
            
            // Get height value from pixel data
            unsigned char* pixelOffset = data + (pixelCol + width * pixelRow) * nrChannels;
            unsigned char heightValue = pixelOffset[0];
            
            // Convert to world coordinates
            float worldX = -TERRAIN_HALF_SIZE + (pixelRow * TERRAIN_SIZE / (TERRAIN_SIZE - 1.0f));
            float worldY = static_cast<float>(heightValue) * HEIGHT_SCALE - HEIGHT_OFFSET;
            float worldZ = -TERRAIN_HALF_SIZE + (pixelCol * TERRAIN_SIZE / (TERRAIN_SIZE - 1.0f));
            
            vertices.push_back(worldX);
            vertices.push_back(worldY);
            vertices.push_back(worldZ);
        }
    }
    
    std::cout << "Generated " << vertices.size() / 3 << " vertices in " 
              << vertexRows << "x" << vertexCols << " grid" << std::endl;
    
    // Generate triangle strip indices
    for (int row = 0; row < vertexRows - 1; ++row) {
        for (int col = 0; col < vertexCols; ++col) {
            // Add two vertices per column to create triangle strip
            indices.push_back(col + vertexCols * row);        // Current row
            indices.push_back(col + vertexCols * (row + 1));  // Next row
        }
    }
    
    std::cout << "Generated " << indices.size() << " indices for triangle strips" << std::endl;
    
    // Calculate rendering parameters
    numStrips = vertexRows - 1;
    numTrisPerStrip = vertexCols * 2;
    
    // Clean up image data
    stbi_image_free(data);
    
    // Create OpenGL objects
    vbo = new VertexBuffer(vertices.data(), vertices.size() * sizeof(float));
    ebo = new IndexBuffer(indices.data(), indices.size() * sizeof(unsigned int));
    
    // Setup vertex array object
    vao.Bind();
    vbo->Bind();
    ebo->Bind();
    
    VertexBufferLayout layout;
    layout.Push<float>(3);  // Position: x, y, z
    vao.AddBuffer(*vbo, layout);
    
    // Unbind all objects
    vao.Unbind();
    vbo->Unbind();
    ebo->Unbind();
}

// ============================================================================
// DESTRUCTOR
// ============================================================================
Dem::~Dem() {
    delete vbo;
    delete ebo;
}

// ============================================================================
// RENDERING
// ============================================================================
void Dem::Draw(Shader& shader) const {
    shader.Bind();
    vao.Bind();
    ebo->Bind();
    
    // Set polygon mode based on wireframe setting
    if (g_appState.wireframeMode) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    } else {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    
    // Render triangle strips
    for (unsigned int strip = 0; strip < numStrips; ++strip) {
        const void* offset = reinterpret_cast<void*>(
            sizeof(unsigned int) * numTrisPerStrip * strip
        );
        
        glDrawElements(
            GL_TRIANGLE_STRIP,      // Primitive type
            numTrisPerStrip,        // Number of vertices per strip
            GL_UNSIGNED_INT,        // Index data type
            offset                  // Offset into index buffer
        );
    }
    
    // Reset polygon mode if it was changed
    if (g_appState.wireframeMode) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    
    // Unbind objects
    vao.Unbind();
    shader.Unbind();
}
