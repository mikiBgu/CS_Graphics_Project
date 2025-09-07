#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <opencv2/core.hpp>
#include <opencv2/features2d.hpp>
#include <vector>
#include <glm/gtc/quaternion.hpp>
#include "Camera.h"

// ============================================================================
// CONSTANTS
// ============================================================================
namespace Constants {
    static const unsigned int SCREEN_WIDTH = 1280;
    static const unsigned int SCREEN_HEIGHT = 720;
    static const float VIEWPORT_ASPECT_RATIO = static_cast<float>(SCREEN_WIDTH/2) / static_cast<float>(SCREEN_HEIGHT);
    static const float CAMERA_NEAR_PLANE = 0.1f;
    static const float CAMERA_FAR_PLANE = 10000000.0f;
    
    // Default camera positions
    static const glm::vec3 DEFAULT_VIEW_POSITION(0.0f, 0.0f, 0.0f);
    static const glm::vec3 DEFAULT_GLOBAL_POSITION(1024.0f, 2500.0f, 1024.0f);
    static const glm::vec3 DEFAULT_UP_VECTOR(0.0f, 1.0f, 0.0f);
    static const float DEFAULT_YAW = -160.0f;
    static const float DEFAULT_PITCH = -60.0f;
}

// ============================================================================
// DATA STRUCTURES
// ============================================================================
struct Pose {
    glm::vec3 position;
    glm::quat rotation;
};

struct CameraPosition {
    glm::vec3 position;
    glm::vec3 orientation;
    float yaw;
    float pitch;
};

struct PickedPoint {
    glm::vec3 worldPosition;  // 3D world position
    glm::vec2 mousePosition;  // Viewport coordinates
    glm::vec2 windowCoords;   // Original window coordinates
    glm::vec3 color;         // Color for visualization
};

// --- Part D: 2D Feature Matching data ---
struct FeatureKeyframe {
    std::vector<cv::KeyPoint> keypoints;
    cv::Mat descriptors;                             // SIFT descriptors
    std::vector<glm::vec3> keypointWorld;            // per-keypoint 3D world pos (via picking)
};

struct Feature2DState {
    bool enabled = false;                            // toggled with 'F'
    bool requestIndexSnapshot = false;               // 'I' requests an index at end of this frame
    bool requestMatchNow = false;                    // 'B' while recording triggers matching
    bool requestGenerateDataset = false;             // 'G' requests automatic dataset generation
    std::vector<FeatureKeyframe> db;                 // reference views
};

// ============================================================================
// APPLICATION STATE
// ============================================================================
struct ApplicationState {
    // Timing
    float deltaTime = 0.0f;
    float lastFrame = 0.0f;
    
    // Cameras
    Camera camera_view{Constants::DEFAULT_VIEW_POSITION, Constants::DEFAULT_UP_VECTOR, Constants::DEFAULT_YAW, Constants::DEFAULT_PITCH};
    Camera camera_global{Constants::DEFAULT_GLOBAL_POSITION, Constants::DEFAULT_UP_VECTOR, Constants::DEFAULT_YAW, Constants::DEFAULT_PITCH};
    std::vector<Camera> calculated_cameras;
    size_t currentCalculatedIndex = 0;
    Camera* activeCam = &camera_view;
    
    // Recording and playback
    std::vector<Pose> flightPath;
    std::vector<CameraPosition> cameraPositions;
    size_t currentPositionIndex = 0;
    bool recording = false;
    bool playbackMode = false;
    
    // Mouse and input state
    bool firstMouse = true;
    double lastMouseX = Constants::SCREEN_WIDTH * 0.5;
    double lastMouseY = Constants::SCREEN_HEIGHT * 0.5;
    
    // Rendering modes
    bool wireframeMode = false;
    bool showCalculatedView = false;
    bool viewingCalculatedCamera = false;
    
    // Point picking
    std::vector<PickedPoint> pickedPoints;
    bool colorPickingMode = false;
    
    // OpenGL resources for picking
    GLuint pickingFBO = 0;
    GLuint pickingTexture = 0;
    GLuint pickingDepthBuffer = 0;

    // Part D state
    Feature2DState feature2d;
    
    // Input state tracking
    bool ctrlROk = true;
};

// Global application state instance
extern ApplicationState g_appState;
