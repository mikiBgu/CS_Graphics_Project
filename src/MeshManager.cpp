#include "MeshManager.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ============================================================================
// MESH GENERATION FUNCTIONS
// ============================================================================

void MeshManager::createSphereMesh(std::vector<float>& vertices, std::vector<unsigned int>& indices, 
                                  float radius, int sectors, int stacks) {
    vertices.clear();
    indices.clear();
    
    // Generate vertices
    for (int i = 0; i <= stacks; ++i) {
        float stackAngle = M_PI / 2 - i * M_PI / stacks;
        float xy = radius * cosf(stackAngle);
        float z = radius * sinf(stackAngle);
        
        for (int j = 0; j <= sectors; ++j) {
            float sectorAngle = j * 2 * M_PI / sectors;
            float x = xy * cosf(sectorAngle);
            float y = xy * sinf(sectorAngle);
            
            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);
        }
    }
    
    // Generate indices
    for (int i = 0; i < stacks; ++i) {
        int k1 = i * (sectors + 1);
        int k2 = k1 + sectors + 1;
        
        for (int j = 0; j < sectors; ++j, ++k1, ++k2) {
            if (i != 0) {
                indices.push_back(k1);
                indices.push_back(k2);
                indices.push_back(k1 + 1);
            }
            
            if (i != (stacks - 1)) {
                indices.push_back(k1 + 1);
                indices.push_back(k2);
                indices.push_back(k2 + 1);
            }
        }
    }
}

void MeshManager::createArrowMesh(std::vector<float>& vertices, std::vector<unsigned int>& indices, float length) {
    vertices.clear();
    indices.clear();
    
    // Arrow shaft (very thin cylinder to approximate a line)
    const int segments = 8;
    const float radius = length * 0.02f;
    const float shaftLength = length * 0.7f;
    
    // Create cylinder vertices
    for (int i = 0; i <= segments; i++) {
        float angle = static_cast<float>(i) / segments * 2.0f * M_PI;
        float x = cos(angle) * radius;
        float y = sin(angle) * radius;
        
        // Start of cylinder
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(0.0f);
        
        // End of cylinder
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(-shaftLength);
    }
    
    // Create cylinder indices (wrap-around between segment rings)
    for (int i = 0; i < segments; i++) {
        int curr = i * 2;
        int next = (i + 1) * 2; // valid because we created (segments + 1) rings

        // First triangle of quad
        indices.push_back(curr);
        indices.push_back(curr + 1);
        indices.push_back(next);

        // Second triangle of quad
        indices.push_back(curr + 1);
        indices.push_back(next + 1);
        indices.push_back(next);
    }
    
    // Arrow head (simple triangle pointing in -Z)
    const float arrowHeadWidth = length * 0.15f;  // width of the triangle base
    const float arrowStartZ    = -shaftLength;    // base lies at end of shaft
    const float arrowTipZ      = -length;         // tip of the arrow

    // Tip vertex
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(arrowTipZ);

    // Base left
    vertices.push_back(-arrowHeadWidth);
    vertices.push_back(0.0f);
    vertices.push_back(arrowStartZ);

    // Base right
    vertices.push_back(arrowHeadWidth);
    vertices.push_back(0.0f);
    vertices.push_back(arrowStartZ);

    int tip   = static_cast<int>(vertices.size() / 3) - 3;
    int left  = tip + 1;
    int right = tip + 2;

    // Front
    indices.push_back(tip);
    indices.push_back(left);
    indices.push_back(right);
    // Back (double-sided)
    indices.push_back(tip);
    indices.push_back(right);
    indices.push_back(left);
}

// ============================================================================
// BUFFER MANAGEMENT FUNCTIONS
// ============================================================================

MeshBuffers MeshManager::createMeshBuffers(const std::vector<float>& vertices, 
                                          const std::vector<unsigned int>& indices) {
    MeshBuffers buffers;
    buffers.indexCount = indices.size();
    
    glGenVertexArrays(1, &buffers.vao);
    glGenBuffers(1, &buffers.vbo);
    glGenBuffers(1, &buffers.ebo);
    
    glBindVertexArray(buffers.vao);
    glBindBuffer(GL_ARRAY_BUFFER, buffers.vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
    
    return buffers;
}

void MeshManager::deleteMeshBuffers(const MeshBuffers& buffers) {
    glDeleteBuffers(1, &buffers.ebo);
    glDeleteBuffers(1, &buffers.vbo);
    glDeleteVertexArrays(1, &buffers.vao);
}

MeshBuffers MeshManager::createTexturedQuad(float width, float height) {
    // Quad centered at origin in X-Y plane, facing +Z
    float hw = width * 0.5f;
    float hh = height * 0.5f;

    // Interleaved: position (x,y,z) then texcoord (u,v)
    std::vector<float> v = {
        // x      y      z    u   v
        -hw, -hh, 0.0f, 0.0f, 0.0f,
         hw, -hh, 0.0f, 1.0f, 0.0f,
         hw,  hh, 0.0f, 1.0f, 1.0f,
        -hw,  hh, 0.0f, 0.0f, 1.0f,
    };

    std::vector<unsigned int> idx = { 0, 1, 2, 2, 3, 0 };

    MeshBuffers buffers;
    buffers.indexCount = idx.size();

    glGenVertexArrays(1, &buffers.vao);
    glGenBuffers(1, &buffers.vbo);
    glGenBuffers(1, &buffers.ebo);

    glBindVertexArray(buffers.vao);
    glBindBuffer(GL_ARRAY_BUFFER, buffers.vbo);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);

    // position (location=0)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    // texcoord (location=1)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));

    glBindVertexArray(0);
    return buffers;
}

// ============================================================================
// STATIC MESH CACHE MANAGEMENT
// ============================================================================

void MeshManager::initializeStaticMeshes(StaticMeshCache& cache) {
    if (cache.initialized) return;
    
    // Create sphere mesh
    std::vector<float> sphereVertices;
    std::vector<unsigned int> sphereIndices;
    createSphereMesh(sphereVertices, sphereIndices);
    cache.sphere = createMeshBuffers(sphereVertices, sphereIndices);
    
    // Create arrow mesh
    std::vector<float> arrowVertices;
    std::vector<unsigned int> arrowIndices;
    createArrowMesh(arrowVertices, arrowIndices);
    cache.arrow = createMeshBuffers(arrowVertices, arrowIndices);
    
    // Textured quad for sprites/billboards
    cache.quadTextured = createTexturedQuad(20.0f, 20.0f);

    cache.initialized = true;
}

void MeshManager::cleanupStaticMeshes(StaticMeshCache& cache) {
    if (!cache.initialized) return;
    
    deleteMeshBuffers(cache.sphere);
    deleteMeshBuffers(cache.arrow);
    deleteMeshBuffers(cache.quadTextured);
    cache.initialized = false;
}
