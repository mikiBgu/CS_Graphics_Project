#include "Dem.h"
#include "VertexBufferLayout.h"
#include <stb/stb_image.h>
#include <iostream>
#include <glm/glm.hpp>

Dem::Dem(const std::string &DemPath) {
    // Load heightmap using stb_image
    unsigned char *data = stbi_load(DemPath.c_str(), &width, &height, &nrChannels, 0);
    if (!data) {
        std::cerr << "Failed to load height map: " << DemPath << std::endl;
        return;
    }
    
    // Find the min and max height for normalization
    unsigned char minHeight = 255;
    unsigned char maxHeight = 0;
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            unsigned char* texel = data + (j + width * i) * nrChannels;
            unsigned char y = texel[0];
            if (y < minHeight) minHeight = y;
            if (y > maxHeight) maxHeight = y;
        }
    }
    
    // Populate vertices with (x, y, z, r, g, b) for each heightmap texel
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            unsigned char* texel = data + (j + width * i) * nrChannels;
            unsigned char y = texel[0];  // Use the grayscale value for height
            
            // Normalize height to [0,1] range
            float normalizedHeight = (float)(y - minHeight) / (maxHeight - minHeight);
            
            // Vertex positions (x, y, z)
            vertices.push_back(-width / 2.0f + j);         // x
            vertices.push_back((int)y * yScale - yShift);  // y (height)
            vertices.push_back(-height / 2.0f + i);        // z
            
            // Add color based on height (r, g, b)
            // Lower elevations are blue, higher are green to white
            if (normalizedHeight < 0.3f) {
                // Deep blue to light blue
                vertices.push_back(0.0f);                         // r
                vertices.push_back(0.2f + normalizedHeight);      // g
                vertices.push_back(0.5f + normalizedHeight * 0.5f); // b
            } else if (normalizedHeight < 0.6f) {
                // Blue-green to green
                vertices.push_back(normalizedHeight - 0.3f);      // r
                vertices.push_back(0.3f + normalizedHeight * 0.5f); // g
                vertices.push_back(0.7f - normalizedHeight * 0.5f); // b
            } else {
                // Green to white (snow)
                vertices.push_back(0.3f + normalizedHeight * 0.7f); // r
                vertices.push_back(0.6f + normalizedHeight * 0.4f); // g
                vertices.push_back(0.2f + normalizedHeight * 0.8f); // b
            }
        }
    }
    
    stbi_image_free(data);
    
    // Generate indices for drawing the terrain as triangles (each quad is split into two triangles)
    for (int i = 0; i < height - 1; i++) {
        for (int j = 0; j < width - 1; j++) {
            indices.push_back(j + width * i);             // top-left
            indices.push_back(j + width * (i + 1));       // bottom-left
            indices.push_back(j + 1 + width * i);         // top-right
            
            indices.push_back(j + 1 + width * i);         // top-right
            indices.push_back(j + width * (i + 1));       // bottom-left
            indices.push_back(j + 1 + width * (i + 1));   // bottom-right
        }
    }
    
    // Create VBO, EBO, and VAO
    vbo = new VertexBuffer(&vertices[0], vertices.size() * sizeof(float));
    ebo = new IndexBuffer(&indices[0], indices.size());
    
    vao.Bind();
    vbo->Bind();
    ebo->Bind();
    
    // Set vertex attribute layout for (x, y, z) positions and (r, g, b) colors
    VertexBufferLayout layout;
    layout.Push<float>(3);  // Position (x, y, z)
    layout.Push<float>(3);  // Color (r, g, b)
    
    vao.AddBuffer(*vbo, layout);
    
    // Unbind buffers and VAO
    vao.Unbind();
    vbo->Unbind();
    ebo->Unbind();
}

void Dem::Draw(Shader &shader) const {
    // Bind shader and VAO
    shader.Bind();
    vao.Bind();
    ebo->Bind();
    
    // Draw elements using triangles
    glDrawElements(GL_TRIANGLE_STRIP, indices.size(), GL_UNSIGNED_INT, 0);
    
    // Unbind VAO and shader
    vao.Unbind();
    shader.Unbind();
}