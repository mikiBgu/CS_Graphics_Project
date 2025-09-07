#pragma once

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
