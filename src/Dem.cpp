#include "Dem.h"
#include "VertexBufferLayout.h"
#include <stb/stb_image.h>
#include <iostream>
#include <glm/glm.hpp>

Dem::Dem(const std::string &DemPath) {
    // Load heightmap using stb_image
    stbi_set_flip_vertically_on_load(true); // Match tutorial convention
    unsigned char *data = stbi_load(DemPath.c_str(), &width, &height, &nrChannels, 0);
    if (!data) {
        std::cerr << "Failed to load height map: " << DemPath << std::endl;
        return;
    }
    
    std::cout << "Loaded heightmap of size " << height << " x " << width << std::endl;
    
    // Clear previous data if any
    vertices.clear();
    indices.clear();
    
    // Following tutorial approach for vertex data
    float yScale = 64.0f / 256.0f; 
    float yShift = 16.0f;
    int rez = 1; // Resolution factor, 1 means use every pixel
    
    // Step 1: Generate vertices - using tutorial approach
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            unsigned char* pixelOffset = data + (j + width * i) * nrChannels;
            unsigned char y = pixelOffset[0]; // Height value
            
            // Push vertex position (x, y, z)
            vertices.push_back(-height / 2.0f + height * i / (float)height); // vx
            vertices.push_back((int)y * yScale - yShift); // vy
            vertices.push_back(-width / 2.0f + width * j / (float)width); // vz
            
            // Note: We're only storing position data here, not color
            // This matches the tutorial which only uses position data
        }
    }
    
    std::cout << "Loaded " << vertices.size() / 3 << " vertices" << std::endl;
    
    // Step 2: Generate indices for triangle strips - directly from tutorial
    for (unsigned i = 0; i < height - 1; i += rez) {
        for (unsigned j = 0; j < width; j += rez) {
            for (unsigned k = 0; k < 2; k++) {
                indices.push_back(j + width * (i + k * rez));
            }
        }
    }
    
    std::cout << "Loaded " << indices.size() << " indices" << std::endl;
    
    // Calculate terrain statistics for rendering
    numStrips = (height - 1) / rez;
    numTrisPerStrip = (width / rez) * 2 - 2;
    
    std::cout << "Created lattice of " << numStrips << " strips with " 
              << numTrisPerStrip << " triangles each" << std::endl;
    std::cout << "Created " << numStrips * numTrisPerStrip << " triangles total" << std::endl;
    
    // Free the image data
    stbi_image_free(data);
    
    // Create OpenGL objects
    vbo = new VertexBuffer(&vertices[0], vertices.size() * sizeof(float));
    ebo = new IndexBuffer(&indices[0], indices.size());
    
    // Set up vertex attributes
    vao.Bind();
    vbo->Bind();
    ebo->Bind();
    
    VertexBufferLayout layout;
    layout.Push<float>(3); // Position (x, y, z) only
    vao.AddBuffer(*vbo, layout);
    
    // Unbind everything
    vao.Unbind();
    vbo->Unbind();
    ebo->Unbind();
}

Dem::~Dem() {
    delete vbo;
    delete ebo;
}

void Dem::Draw(Shader &shader) const {
    shader.Bind();
    vao.Bind();
    ebo->Bind();
    
    // Toggle wireframe mode if requested
    if (wireframeMode) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    } else {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    
    // Draw using triangle strips as in tutorial
    for (unsigned strip = 0; strip < numStrips; strip++) {
        glDrawElements(GL_TRIANGLE_STRIP,          // primitive type
                      numTrisPerStrip + 2,        // number of indices (tris + 2)
                      GL_UNSIGNED_INT,            // index data type
                      (void*)(sizeof(unsigned) * (numTrisPerStrip + 2) * strip)); // offset
    }
    
    // Reset polygon mode to default
    if (wireframeMode) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    
    // Unbind everything
    vao.Unbind();
    shader.Unbind();
}