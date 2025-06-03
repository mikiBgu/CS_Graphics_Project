#include "Dem.h"
#include "VertexBufferLayout.h"
#include <stb/stb_image.h>
#include <iostream>
#include <glm/glm.hpp>

Dem::Dem(const std::string &DemPath, int textureSize){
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
    //textures.clear();
    
    // Following tutorial approach for vertex data
    float yScale = 128.0f / 256.0f;  // Doubled the height scale
    float yShift = 32.0f;            // Doubled the shift to maintain proportions
    int rez = 8; // Resolution factor, 1 means use every pixel
    
    // // Calculate number of textures needed
    // int numTexturesX = (width + textureSize - 1) / textureSize;
    // int numTexturesY = (height + textureSize - 1) / textureSize;
    
    // // Create textures for each tile
    // for (int ty = 0; ty < numTexturesY; ty++) {
    //     for (int tx = 0; tx < numTexturesX; tx++) {
    //         // Calculate tile dimensions
    //         int tileWidth = std::min(textureSize, width - tx * textureSize);
    //         int tileHeight = std::min(textureSize, height - ty * textureSize);
            
    //         // Create texture data for this tile
    //         std::vector<unsigned char> tileData(tileWidth * tileHeight * 4, 0);
    //         for (int y = 0; y < tileHeight; y++) {
    //             for (int x = 0; x < tileWidth; x++) {
    //                 int srcX = tx * textureSize + x;
    //                 int srcY = ty * textureSize + y;
    //                 if (srcX < width && srcY < height) {
    //                     unsigned char* pixelOffset = data + (srcX + width * srcY) * nrChannels;
    //                     unsigned char height = pixelOffset[0];
                        
    //                     // Store height in RGBA format, using exact same calculation as vertex heights
    //                     int idx = (y * tileWidth + x) * 4;
    //                     float vertexHeight = (int)height * yScale - yShift;
    //                     float normalizedHeight = (vertexHeight + 16.0f) / 64.0f;  // Match original vertex height normalization
    //                     normalizedHeight = std::max(0.0f, std::min(1.0f, normalizedHeight));
    //                     unsigned char normalizedByte = (unsigned char)(normalizedHeight * 255.0f);
    //                     tileData[idx] = normalizedByte;     // R
    //                     tileData[idx + 1] = normalizedByte; // G
    //                     tileData[idx + 2] = normalizedByte; // B
    //                     tileData[idx + 3] = 255;    // A
    //                 }
    //             }
    //         }
            
    //         // Create texture from tile data
    //         unsigned int textureID;
    //         glGenTextures(1, &textureID);
    //         glBindTexture(GL_TEXTURE_2D, textureID);
    //         glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, tileWidth, tileHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, tileData.data());
    //         glGenerateMipmap(GL_TEXTURE_2D);
            
    //         // Create Texture object and store it
    //         Texture* texture = new Texture(textureID, tileWidth, tileHeight);
    //         textures.push_back(texture);

    
    
    // Step 1: Generate vertices with texture coordinates
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            unsigned char* pixelOffset = data + (j + width * i) * nrChannels;
            unsigned char y = pixelOffset[0]; // Height value
            
            // // Push vertex position (x, y, z)
            // vertices.push_back(-height / 2.0f + height * i / (float)height); // vx
            // vertices.push_back((int)y * yScale - yShift); // vy
            // vertices.push_back(-width / 2.0f + width * j / (float)width); // vz
            vertices.push_back( -height/2.0f + i );        // v.x
            vertices.push_back( (int)y * yScale - yShift); // v.y
            vertices.push_back( -width/2.0f + j );        // v.z
                
            // Push texture coordinates
            // float texX = (float)j / width;
            // float texY = (float)i / height;
            // vertices.push_back(texX); // u
            // vertices.push_back(texY); // v
        }
    }
    
    std::cout << "Loaded " << vertices.size() / 5 << " vertices" << std::endl;
    
    // Step 2: Generate indices for triangle strips
    for (int i = 0; i < height - 1; i += rez) {
        for (int j = 0; j < width; j += rez) {
            for (int k = 0; k < 2; k++) {
                indices.push_back(j + width * (i + k * rez));
            }
        }
    }
    
    std::cout << "Loaded " << indices.size() << " indices" << std::endl;
    
    // Calculate terrain statistics for rendering
    numStrips = (height - 1) / rez;
    numTrisPerStrip = (width / rez) * 2 - 2;  // Each strip needs width*2 vertices, but creates width*2-2 triangles
    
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
    layout.Push<float>(3); // Position (x, y, z)
    //layout.Push<float>(2); // Texture coordinates (u, v)
    vao.AddBuffer(*vbo, layout);
    
    // Unbind everything
    vao.Unbind();
    vbo->Unbind();
    ebo->Unbind();
}

Dem::~Dem() {
    delete vbo;
    delete ebo;
    // for (Texture* texture : textures) {
    //     delete texture;
    // }
}

// Texture* Dem::GetTextureAt(int x, int y) const {
//     int tx = x / textureSize;
//     int ty = y / textureSize;
//     int numTexturesX = (width + textureSize - 1) / textureSize;
//     return textures[ty * numTexturesX + tx];
// }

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
        // Calculate which texture to use for this strip
        // int texY = (strip * textureSize) / height;
        // int texX = 0;
        // Texture* texture = GetTextureAt(texX, texY);
        // if (texture) {
        //     texture->Bind(0);
        //     shader.SetUniform1i("u_Texture", 0);
        // }
        
        glDrawElements(GL_TRIANGLE_STRIP,          // primitive type
                      numTrisPerStrip + 2,        // number of vertices in strip (tris + 2)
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