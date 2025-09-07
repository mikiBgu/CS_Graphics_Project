#pragma once

#include "Shader.h"
#include "Dem.h"
#include "MeshManager.h"
#include <GLFW/glfw3.h>
#include "ApplicationState.h"
#include "InputHandler.h"
#include "Renderer.h"
#include "MeshManager.h"
#include "CameraController.h"
#include "RecordingManager.h"
#include "Feature2DManager.h"
#include <iostream>

class Application {
public:
    Application();
    ~Application();
    
    // Main application lifecycle
    int run();
    
private:
    // Initialization
    bool initializeWindow();
    bool initializeOpenGL();
    void initializeResources();
    
    // Main loop
    void processFrame();
    void updateTiming();
    void handleFeature2DRequests();
    
    // Cleanup
    void cleanup();
    
    // Member variables
    GLFWwindow* m_window;
    Shader* m_shader;
    Dem* m_terrain;
};
