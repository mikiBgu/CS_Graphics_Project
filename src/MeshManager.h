#pragma once

#include <glad/glad.h>
#include <vector>
#include <cmath>

// ============================================================================
// MESH MANAGEMENT
// ============================================================================

struct MeshBuffers {
    GLuint vao, vbo, ebo;
    size_t indexCount;
};

struct StaticMeshCache {
    MeshBuffers sphere;
    MeshBuffers arrow;
    MeshBuffers quadTextured;
    bool initialized = false;
};

class MeshManager {
public:
    // Mesh generation functions
    static void createSphereMesh(std::vector<float>& vertices, std::vector<unsigned int>& indices, 
                                float radius = 2.0f, int sectors = 16, int stacks = 16);
    static void createArrowMesh(std::vector<float>& vertices, std::vector<unsigned int>& indices, 
                               float length = 20.0f);
    
    // Buffer management functions
    static MeshBuffers createMeshBuffers(const std::vector<float>& vertices, 
                                        const std::vector<unsigned int>& indices);
    static void deleteMeshBuffers(const MeshBuffers& buffers);
    static MeshBuffers createTexturedQuad(float width = 20.0f, float height = 20.0f);
    
    // Static mesh cache management
    static void initializeStaticMeshes(StaticMeshCache& cache);
    static void cleanupStaticMeshes(StaticMeshCache& cache);
};
