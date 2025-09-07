#include "InputHandler.h"
#include "ApplicationState.h"
#include <glm/glm.hpp>
#include <iostream>
#include <cmath>

// Forward declarations for functions that will remain in main.cpp for now
// (These will be moved to other modules later)
extern void togglePlaybackMode();
extern void navigateRecordedPositions(int direction);
extern void toggleRecording();
extern void Feature2D_Toggle();
extern void Feature2D_ClearDB();
extern void addCameraPosition();
extern void calculateCameraPose();
extern void resetCameras();
extern void switchCameraView();
extern void navigateCalculatedCameras(int direction);

// ============================================================================
// INPUT PROCESSING FUNCTIONS
// ============================================================================

void InputHandler::processInput(GLFWwindow* window) {
    // Exit application
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }
    
    // Camera switching
    static bool tabPressed = false;
    if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS && !tabPressed) {
        g_appState.activeCam = (g_appState.activeCam == &g_appState.camera_view) ? 
                               &g_appState.camera_global : &g_appState.camera_view;
        tabPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_RELEASE) {
        tabPressed = false;
    }

    // Handle Ctrl+R for playback mode
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS && 
        glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS && 
        g_appState.ctrlROk) {
        togglePlaybackMode();
        g_appState.ctrlROk = false;
    }
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_RELEASE) {
        g_appState.ctrlROk = true;
    }

    // Camera movement
    if (!g_appState.playbackMode) {
        // Normal camera movement
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
            g_appState.activeCam->ProcessKeyboard(FORWARD, g_appState.deltaTime);
        }
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
            g_appState.activeCam->ProcessKeyboard(BACKWARD, g_appState.deltaTime);
        }
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
            g_appState.activeCam->ProcessKeyboard(LEFT, g_appState.deltaTime);
        }
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
            g_appState.activeCam->ProcessKeyboard(RIGHT, g_appState.deltaTime);
        }
    } else {
        // Playback mode navigation
        static bool leftPressed = false, rightPressed = false;
        
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS && !leftPressed) {
            navigateRecordedPositions(-1);
            leftPressed = true;
        }
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_RELEASE) {
            leftPressed = false;
        }
        
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS && !rightPressed) {
            navigateRecordedPositions(1);
            rightPressed = true;
        }
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_RELEASE) {
            rightPressed = false;
        }
    }

    // Recording controls
    static bool rPressed = false;
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS && !rPressed) {
        // Only allow recording if not in playback mode
        if (!g_appState.playbackMode) {
            toggleRecording();
        }
        rPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_RELEASE) {
        rPressed = false;
    }
    
    // --- Part D: toggle feature mode ---
    static bool fPressed = false;
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS && !fPressed) {
        Feature2D_Toggle();
        fPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_RELEASE) fPressed = false;

    // --- Part D: index current view (deferred to end of frame) ---
    static bool iPressed = false;
    if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS && !iPressed) {
        if (g_appState.feature2d.enabled) {
            g_appState.feature2d.requestIndexSnapshot = true;
            std::cout << "[Feature2D] Index snapshot requested" << std::endl;
        } else {
            std::cout << "[Feature2D] Feature mode not enabled. Press 'F' first." << std::endl;
        }
        iPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_I) == GLFW_RELEASE) iPressed = false;

    // --- Part D: clear database ---
    static bool kPressed = false;
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS && !kPressed) {
        if (g_appState.feature2d.enabled) {
            Feature2D_ClearDB();
        }
        kPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_RELEASE) kPressed = false;

    // --- Part D: generate automatic dataset ---
    static bool gPressed = false;
    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS && !gPressed) {
        if (g_appState.feature2d.enabled) {
            g_appState.feature2d.requestGenerateDataset = true;
            std::cout << "[AutoDataset] Dataset generation requested" << std::endl;
        }
        gPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_RELEASE) gPressed = false;

    // Add position when B is pressed in recording mode
    static bool bPressed = false;
    if (g_appState.recording && !g_appState.playbackMode &&
        glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS && !bPressed) {
        addCameraPosition();                       // (already there)
        if (g_appState.feature2d.enabled) {
            g_appState.feature2d.requestMatchNow = true;  // <-- ADD THIS
            std::cout << "[Feature2D] Match requested" << std::endl;
        }
        bPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_B) == GLFW_RELEASE) {
        bPressed = false;
    }

    // Wireframe toggle
    static bool spacePressed = false;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && !spacePressed) {
        g_appState.wireframeMode = !g_appState.wireframeMode;
        glPolygonMode(GL_FRONT_AND_BACK, g_appState.wireframeMode ? GL_LINE : GL_FILL);
        spacePressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_RELEASE) {
        spacePressed = false;
    }

    // Point picking mode toggle
    static bool pPressed = false;
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS && !pPressed) {
        g_appState.colorPickingMode = !g_appState.colorPickingMode;
        glfwSetInputMode(window, GLFW_CURSOR, 
                        g_appState.colorPickingMode ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
        pPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_RELEASE) {
        pPressed = false;
    }

    // Clear picked points
    static bool xPressed = false;
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS && !xPressed) {
        g_appState.pickedPoints.clear();
        xPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_RELEASE) {
        xPressed = false;
    }

    // Calculate camera pose
    static bool cPressed = false;
    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS && !cPressed) {
        calculateCameraPose();
        cPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_RELEASE) {
        cPressed = false;
    }

    // Reset everything
    static bool qPressed = false;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS && !qPressed) {
        resetCameras();
        qPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_RELEASE) {
        qPressed = false;
    }

    // Camera view switching
    static bool vPressed = false;
    if (glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS && !vPressed) {
        switchCameraView();
        vPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_V) == GLFW_RELEASE) {
        vPressed = false;
    }

    // Navigate calculated cameras
    static bool nPressed = false, mPressed = false;
    if (!g_appState.calculated_cameras.empty()) {
        if (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS && !nPressed) {
            navigateCalculatedCameras(1);
            nPressed = true;
        }
        if (glfwGetKey(window, GLFW_KEY_N) == GLFW_RELEASE) {
            nPressed = false;
        }
        
        if (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS && !mPressed) {
            navigateCalculatedCameras(-1);
            mPressed = true;
        }
        if (glfwGetKey(window, GLFW_KEY_M) == GLFW_RELEASE) {
            mPressed = false;
        }
    }
}

// ============================================================================
// GLFW CALLBACK FUNCTIONS
// ============================================================================

void InputHandler::mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (g_appState.firstMouse) {
        g_appState.lastMouseX = xpos;
        g_appState.lastMouseY = ypos;
        g_appState.firstMouse = false;
    }
    
    if (!g_appState.colorPickingMode) {  // Only process camera movement when not in picking mode
        float xoffset = static_cast<float>(xpos - g_appState.lastMouseX);
        float yoffset = static_cast<float>(g_appState.lastMouseY - ypos);  // Reversed since y-coordinates go from bottom to top
        g_appState.lastMouseX = xpos;
        g_appState.lastMouseY = ypos;
        g_appState.activeCam->ProcessMouseMovement(xoffset, yoffset);
    }
}

void InputHandler::mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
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

void InputHandler::scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    g_appState.activeCam->ProcessMouseScroll(static_cast<float>(yoffset));
}

void InputHandler::framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

// ============================================================================
// SETUP FUNCTION
// ============================================================================

void InputHandler::setupCallbacks(GLFWwindow* window) {
    glfwSetCursorPosCallback(window, InputHandler::mouse_callback);
    glfwSetScrollCallback(window, InputHandler::scroll_callback);
    glfwSetMouseButtonCallback(window, InputHandler::mouse_button_callback);
    glfwSetFramebufferSizeCallback(window, InputHandler::framebuffer_size_callback);
}
