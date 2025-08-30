#include "Dem.h"
#include "VertexBufferLayout.h"
#include <stb/stb_image.h>
#include <iostream>
#include <glm/glm.hpp>

Dem::Dem(const std::string &DemPath, int textureSize){
    stbi_set_flip_vertically_on_load(true);
    unsigned char *data = stbi_load(DemPath.c_str(), &width, &height, &nrChannels, 0);
    if (!data) {
        std::cerr << "Failed to load height map: " << DemPath << std::endl;
        return;
    }
    
    int rez = 8;
    std::cout << "Using resolution factor rez = " << rez << std::endl;
    std::cout << "Loaded heightmap of size " << height << " x " << width << std::endl;
    
    vertices.clear();
    indices.clear();
    
    float yScale = 128.0f / 256.0f;
    float yShift = 32.0f;
    
    // Generate vertices on a regular grid, ensuring we include the boundary
    int vertexRows = (height - 1) / rez + 1;
    int vertexCols = (width - 1) / rez + 1;
    
    // Calculate grid dimensions first
    vertexRows = (height - 1) / rez + 1;
    vertexCols = (width - 1) / rez + 1;
    
    // Generate vertices with proper bounds checking
    for (int vi = 0; vi < vertexRows; vi++) {
        for (int vj = 0; vj < vertexCols; vj++) {
            // Calculate actual pixel coordinates
            int i = std::min(vi * rez, height - 1);
            int j = std::min(vj * rez, width - 1);
            
            // Get pixel data at (j, i)
            unsigned char* pixelOffset = data + (j + width * i) * nrChannels;
            unsigned char y = pixelOffset[0];
            
            // Use image dimensions directly to ensure square mapping
            vertices.push_back(-1024.0f + (i * 2048.0f / 2047.0f));              // v.x: map to [-1024, +1024]
            vertices.push_back((int)y * yScale - yShift);                         // v.y 
            vertices.push_back(-1024.0f + (j * 2048.0f / 2047.0f));              // v.z: map to [-1024, +1024] 
        }
    }
    
    std::cout << "Generated " << vertices.size() / 3 << " vertices in " << vertexRows << "x" << vertexCols << " grid" << std::endl;
    std::cout << "First vertex: (" << vertices[0] << ", " << vertices[1] << ", " << vertices[2] << ")" << std::endl;
    if (vertices.size() >= 6) {
        std::cout << "Second vertex: (" << vertices[3] << ", " << vertices[4] << ", " << vertices[5] << ")" << std::endl;
    }
    
    // Generate triangle strip indices following the tutorial exactly
    int vertexWidth = vertexCols;
    
    for (int i = 0; i < vertexRows - 1; i++) {       // for each row (strip)
        for (int j = 0; j < vertexCols; j++) {      // for each column
            for (int k = 0; k < 2; k++) {           // for each side of the strip
                indices.push_back(j + vertexWidth * (i + k));
            }
        }
    }
    
    std::cout << "Generated " << indices.size() << " indices for triangle strips" << std::endl;
    
    // Calculate rendering parameters as in tutorial
    numStrips = vertexRows - 1;
    numTrisPerStrip = vertexCols * 2;
    
    stbi_image_free(data);
    
    // Create OpenGL objects
    vbo = new VertexBuffer(&vertices[0], vertices.size() * sizeof(float));
    ebo = new IndexBuffer(&indices[0], indices.size() * sizeof(unsigned int));
    
    vao.Bind();
    vbo->Bind();
    ebo->Bind();
    
    VertexBufferLayout layout;
    layout.Push<float>(3);
    vao.AddBuffer(*vbo, layout);
    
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
    
    if (wireframeMode) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    } else {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    
    // Render triangle strips as in the tutorial
    for (unsigned strip = 0; strip < numStrips; strip++) {
        glDrawElements(GL_TRIANGLE_STRIP,          // primitive type
                      numTrisPerStrip,             // number of vertices per strip
                      GL_UNSIGNED_INT,             // index data type
                      (void*)(sizeof(unsigned int) * numTrisPerStrip * strip)); // offset
    }
    
    if (wireframeMode) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    
    vao.Unbind();
    shader.Unbind();
}