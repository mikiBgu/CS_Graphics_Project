#include "CameraController.h"


void CameraController::calculateCameraPose() {
    if (g_appState.pickedPoints.size() < 4) {
        std::cout << "Not enough points to calculate (need at least 4, have " 
                  << g_appState.pickedPoints.size() << ")" << std::endl;
        return;
    }
    
    // Prepare data for EPNP solver
    std::vector<glm::vec3> points3D;
    std::vector<glm::vec2> points2D;
    
    for (const auto& point : g_appState.pickedPoints) {
        points3D.push_back(point.worldPosition);
        points2D.push_back(point.mousePosition);
    }
    
    // Calculate focal length based on camera FOV
    float fov = glm::radians(g_appState.camera_view.Zoom);
    
    // Solve using EPNP
    auto solutions = EPNPSolver::SolveEPNP(points3D, points2D, fov);
    
    if (!solutions.empty()) {
        const auto& solution = solutions[0];
        
        // Create new calculated camera
        Camera newCalculatedCamera(
            Constants::DEFAULT_VIEW_POSITION,
            Constants::DEFAULT_UP_VECTOR,
            Constants::DEFAULT_YAW,
            Constants::DEFAULT_PITCH
        );
        
        // Set calculated position and orientation
        newCalculatedCamera.m_Position = solution.position;
        
        // Convert quaternion to camera orientation
        glm::mat4 rotationMatrix = glm::mat4_cast(solution.rotation);
        newCalculatedCamera.m_Orientation = glm::normalize(
            glm::vec3(-rotationMatrix[0][2], -rotationMatrix[1][2], -rotationMatrix[2][2])
        );
        
        // Calculate yaw and pitch from the forward vector
        newCalculatedCamera.pitch = glm::degrees(asin(newCalculatedCamera.m_Orientation.y));
        float cosPitch = cos(glm::radians(newCalculatedCamera.pitch));
        if (cosPitch > 0.001f) {
            newCalculatedCamera.yaw = glm::degrees(
                atan2(newCalculatedCamera.m_Orientation.z, newCalculatedCamera.m_Orientation.x)
            );
        } else {
            newCalculatedCamera.yaw = 0.0f; // Gimbal lock case
        }
        
        newCalculatedCamera.UpdateView();
        
        // Add to calculated cameras vector
        g_appState.calculated_cameras.push_back(newCalculatedCamera);
        g_appState.currentCalculatedIndex = g_appState.calculated_cameras.size() - 1;
        g_appState.pickedPoints.clear();
        
        // Enable showing calculated view
        g_appState.showCalculatedView = true;
        
        std::cout << "Camera pose calculated successfully! (Solution " 
                  << g_appState.calculated_cameras.size() << ")" << std::endl;
    } else {
        std::cout << "No solution found for camera pose calculation" << std::endl;
    }
}

void CameraController::resetCameras() {
    // Reset cameras to original positions
    g_appState.camera_view = Camera(
        Constants::DEFAULT_VIEW_POSITION,
        Constants::DEFAULT_UP_VECTOR,
        Constants::DEFAULT_YAW,
        Constants::DEFAULT_PITCH
    );
    g_appState.camera_global = Camera(
        Constants::DEFAULT_GLOBAL_POSITION,
        Constants::DEFAULT_UP_VECTOR,
        Constants::DEFAULT_YAW,
        Constants::DEFAULT_PITCH
    );
    
    // Clear all state
    g_appState.pickedPoints.clear();
    g_appState.calculated_cameras.clear();
    g_appState.flightPath.clear();
    g_appState.cameraPositions.clear();
    g_appState.currentCalculatedIndex = 0;
    g_appState.currentPositionIndex = 0;
    
    // Reset flags
    g_appState.showCalculatedView = false;
    g_appState.viewingCalculatedCamera = false;
    g_appState.recording = false;
    g_appState.playbackMode = false;
    
    // Disable color picking mode if active
    if (g_appState.colorPickingMode) {
        g_appState.colorPickingMode = false;
        // Note: glfwSetInputMode call would need window parameter, handled in main input function
    }
    
    std::cout << "Everything reset to default state" << std::endl;
}

void CameraController::switchCameraView() {
    g_appState.viewingCalculatedCamera = !g_appState.viewingCalculatedCamera;
    if (g_appState.viewingCalculatedCamera && g_appState.calculated_cameras.empty()) {
        g_appState.viewingCalculatedCamera = false;
        std::cout << "No calculated cameras available" << std::endl;
    } else {
        std::cout << (g_appState.viewingCalculatedCamera ? "Viewing calculated camera" : "Viewing true camera") << std::endl;
    }
}

void CameraController::navigateCalculatedCameras(int direction) {
    if (g_appState.calculated_cameras.empty()) return;
    
    if (direction > 0) {
        g_appState.currentCalculatedIndex = (g_appState.currentCalculatedIndex + 1 >= g_appState.calculated_cameras.size() ? g_appState.currentCalculatedIndex : g_appState.currentCalculatedIndex + 1);
    } else {
        g_appState.currentCalculatedIndex = (((int)g_appState.currentCalculatedIndex) - 1 < 0 ? 0 : g_appState.currentCalculatedIndex - 1);
    }
    
    std::cout << "Viewing calculated camera " << g_appState.currentCalculatedIndex + 1 
              << " of " << g_appState.calculated_cameras.size() << std::endl;
}

void CameraController::setupMouseCallback(GLFWwindow* window) {
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
}

void CameraController::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (g_appState.colorPickingMode && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        
        // Check if click is in the right viewport
        if (xpos < Constants::SCREEN_WIDTH / 2) {
            return; // Ignore clicks in left viewport
        }
        
        // Convert window coordinates to viewport coordinates for right viewport
        int viewportX = static_cast<int>(xpos) - Constants::SCREEN_WIDTH / 2;
        int viewportY = Constants::SCREEN_HEIGHT - static_cast<int>(ypos);
        
        // Store the original window coordinates for reference
        glm::vec2 windowCoords(xpos, ypos);
        
        // Read from picking framebuffer
        glBindFramebuffer(GL_READ_FRAMEBUFFER, g_appState.pickingFBO);
        float pixel[4];
        glReadPixels(viewportX, viewportY, 1, 1, GL_RGBA, GL_FLOAT, pixel);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        
        // Convert color back to world position
        glm::vec3 worldPos(
            pixel[0] * 2000.0f - 1000.0f,
            pixel[1] * 2000.0f - 1000.0f,
            pixel[2] * 2000.0f - 1000.0f
        );
        
        // Calculate mouse position in viewport coordinates
        glm::vec2 mousePos(viewportX, viewportY);
        
        // Generate a unique color for this point
        glm::vec3 color(
            std::fmod(g_appState.pickedPoints.size() * 0.1f, 1.0f),
            std::fmod(g_appState.pickedPoints.size() * 0.2f, 1.0f),
            std::fmod(g_appState.pickedPoints.size() * 0.3f, 1.0f)
        );
        
        g_appState.pickedPoints.push_back({worldPos, mousePos, windowCoords, color});
    }
}


/*For Debugging (Pixel perfect colorpicking) */

// void CameraController::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
//     if (g_appState.colorPickingMode && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
//         double xpos, ypos;
//         glfwGetCursorPos(window, &xpos, &ypos);
        
//         // Check if click is in the right viewport
//         if (xpos < Constants::SCREEN_WIDTH / 2) {
//             return; // Ignore clicks in left viewport
//         }
        
//         // Convert window coordinates to viewport coordinates for right viewport
//         int viewportX = static_cast<int>(xpos) - Constants::SCREEN_WIDTH / 2;
//         int viewportY = Constants::SCREEN_HEIGHT - static_cast<int>(ypos);
        
//         // Store the original window coordinates for reference
//         glm::vec2 windowCoords(xpos, ypos);
        
//         // Read from picking framebuffer
//         glBindFramebuffer(GL_READ_FRAMEBUFFER, g_appState.pickingFBO);
//         float pixel[4];
//         glReadPixels(viewportX, viewportY, 1, 1, GL_RGBA, GL_FLOAT, pixel);
//         glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        
//         // Convert color back to world position
//         glm::vec3 worldPos(
//             pixel[0] * 2000.0f - 1000.0f,
//             pixel[1] * 2000.0f - 1000.0f,
//             pixel[2] * 2000.0f - 1000.0f
//         );
        
//         // Calculate mouse position in viewport coordinates
//         glm::vec2 mousePos(viewportX, viewportY);
        
//         // Generate a unique color for this point
//         glm::vec3 color(
//             std::fmod(g_appState.pickedPoints.size() * 0.1f, 1.0f),
//             std::fmod(g_appState.pickedPoints.size() * 0.2f, 1.0f),
//             std::fmod(g_appState.pickedPoints.size() * 0.3f, 1.0f)
//         );
        
//         g_appState.pickedPoints.push_back({worldPos, mousePos, windowCoords, color});
//     }
// }
