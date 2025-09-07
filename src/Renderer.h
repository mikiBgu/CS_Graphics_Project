#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include "Shader.h"
#include "Dem.h"
#include "ApplicationState.h"
#include "MeshManager.h"
#include <iostream>
#include <vector>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

class Renderer {
public:
    // Initialization
    static void initializeOpenGL();
    static void initializePickingFramebuffer();
    
    // Main rendering passes
    static void renderColorPickingPass(Shader& shader, const Dem& terrain);
    static void renderLeftViewport(Shader& shader, const Dem& terrain);
    static void renderRightViewport(Shader& shader, const Dem& terrain);
    
    // Helper rendering functions
    static void renderFlightPath(Shader& shader, const glm::mat4& mvp);
    static void renderCalculatedPath(Shader& shader, const glm::mat4& mvp);
    static void drawPickedPoints(Shader& shader, const glm::mat4& mvp);
    static void drawCameraArrows(Shader& shader, const glm::mat4& mvp);
    
    // Cleanup
    static void cleanup();
    
    // Utility
    static void printControls();
};
