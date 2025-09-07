#pragma once

#include <glm/glm.hpp>

// ============================================================================
// GLOBAL CONSTANTS
// ============================================================================
namespace Constants {
    static const unsigned int SCREEN_WIDTH = 1920;
    static const unsigned int SCREEN_HEIGHT = 1080;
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
