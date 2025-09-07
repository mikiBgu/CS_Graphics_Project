#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "ApplicationState.h"
#include <glm/glm.hpp>
#include <iostream>
#include <cmath>

#include "RecordingManager.h"
#include "CameraController.h"
#include "Feature2DManager.h"

// ============================================================================
// INPUT HANDLER
// ============================================================================

class InputHandler {
public:
    // Main input processing function
    static void processInput(GLFWwindow* window);
    
    // GLFW callback functions
    static void mouse_callback(GLFWwindow* window, double xpos, double ypos);
    static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
    static void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
    static void framebuffer_size_callback(GLFWwindow* window, int width, int height);
    
    // Setup function to register callbacks
    static void setupCallbacks(GLFWwindow* window);
};
