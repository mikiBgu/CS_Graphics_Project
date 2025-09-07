#pragma once

#include "ApplicationState.h"
#include "EPNPSolver.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <cmath>

// Forward declaration
struct GLFWwindow;

class CameraController {
public:
    // Camera pose calculation
    static void calculateCameraPose();
    
    // Camera management
    static void resetCameras();
    static void switchCameraView();
    static void navigateCalculatedCameras(int direction);
    
    // Mouse interaction
    static void setupMouseCallback(GLFWwindow* window);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
};
