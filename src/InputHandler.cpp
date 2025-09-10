#include "InputHandler.h"
#include <string>
#include <vector>


// ============================================================================
// WINDOW TITLE HELPERS (file-local)
// ============================================================================
namespace {
    static const char* kTitleBase = "DEM Navigation";
    static const char* kTitleModeDefault = "Navigation";
    static const char* kTitleModePlayback = "Playback";
    static const char* kTitleModeRecording = "Recording";
    static const char* kTitleModeColorPicking = "Color Picking";
    static const char* kTitleModeFeature2D = "Feature Matching";

    static void updateWindowTitle(GLFWwindow* window) {
        std::vector<std::string> active;
        if (g_appState.playbackMode) {
            std::string label = kTitleModePlayback;
            // Indices for real and calculated sequences
            std::string realIdx;
            if (!g_appState.cameraPositions.empty()) {
                realIdx = std::to_string(static_cast<int>(g_appState.currentPositionIndex + 1)) + "/" +
                          std::to_string(static_cast<int>(g_appState.cameraPositions.size()));
            }
            std::string calcIdx;
            if (!g_appState.calculated_cameras.empty()) {
                calcIdx = std::to_string(static_cast<int>(g_appState.currentCalculatedIndex + 1)) + "/" +
                          std::to_string(static_cast<int>(g_appState.calculated_cameras.size()));
            }
            // Which view is active
            std::string viewStr = g_appState.viewingCalculatedCamera ? "Calculated" : "Real";
            // Build compact label
            label += " [";
            bool wrote = false;
            if (!realIdx.empty()) { label += "Real " + realIdx; wrote = true; }
            if (!calcIdx.empty()) { label += (wrote ? " | " : ""); label += "Calc " + calcIdx; wrote = true; }
            label += "] (Viewing " + viewStr + ")";
            active.push_back(label);
        }
        if (g_appState.recording) active.push_back(std::string(kTitleModeRecording));
        if (g_appState.colorPickingMode) active.push_back(std::string(kTitleModeColorPicking));
        if (g_appState.feature2d.enabled) active.push_back(std::string(kTitleModeFeature2D));
        bool navActive = !g_appState.colorPickingMode && !g_appState.playbackMode;
        if (navActive) active.push_back(std::string(kTitleModeDefault));

        std::string title = std::string(kTitleBase);
        if (active.empty()) {
            title += " - Mode: ";
            title += kTitleModeDefault;
        } else if (active.size() == 1) {
            title += " - Mode: ";
            title += active[0];
        } else {
            title += " - Modes: ";
            for (size_t i = 0; i < active.size(); ++i) {
                if (i > 0) title += " | ";
                title += active[i];
            }
        }
        glfwSetWindowTitle(window, title.c_str());
    }
}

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
        RecordingManager::togglePlaybackMode();
        g_appState.ctrlROk = false;
    }
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_RELEASE) {
        g_appState.ctrlROk = true;
    }

    // Camera movement
    if (!g_appState.playbackMode || g_appState.activeCam == &g_appState.camera_global) {
        // Normal camera movement
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
            g_appState.activeCam->ProcessKeyboard(FORWARD, g_appState.deltaTime, glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS);
        }
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
            g_appState.activeCam->ProcessKeyboard(BACKWARD, g_appState.deltaTime, glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS);
        }
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
            g_appState.activeCam->ProcessKeyboard(LEFT, g_appState.deltaTime, glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS);
        }
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
            g_appState.activeCam->ProcessKeyboard(RIGHT, g_appState.deltaTime, glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS);
        }
    } else {
        // Playback mode navigation
        static bool leftPressed = false, rightPressed = false;
        
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS && !leftPressed) {
            RecordingManager::navigateRecordedPositions(-1);
            leftPressed = true;
        }
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_RELEASE) {
            leftPressed = false;
        }
        
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS && !rightPressed) {
            RecordingManager::navigateRecordedPositions(1);
            rightPressed = true;
        }
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_RELEASE) {
            rightPressed = false;
        }
    }

    // Recording controls
    static bool rPressed = false;
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS && !rPressed && g_appState.ctrlROk) {
        // Only allow recording if not in playback mode
        if (!g_appState.playbackMode) {
            RecordingManager::toggleRecording();
        }
        rPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_RELEASE) {
        rPressed = false;
    }
    
    // --- Part D: toggle feature mode ---
    static bool fPressed = false;
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS && !fPressed) {
        Feature2DManager::toggle();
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
            Feature2DManager::clearDatabase();
        }
        kPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_RELEASE) kPressed = false;

    // Add position when B is pressed in recording mode
    static bool bPressed = false;
    if (g_appState.recording && !g_appState.playbackMode &&
        glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS && !bPressed) {
        RecordingManager::addCameraPosition();                       // (already there)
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
        CameraController::calculateCameraPose();
        cPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_RELEASE) {
        cPressed = false;
    }

    // Reset everything
    static bool qPressed = false;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS && !qPressed) {
        CameraController::resetCameras();
        qPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_RELEASE) {
        qPressed = false;
    }

    // Camera view switching
    static bool vPressed = false;
    if (glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS && !vPressed) {
        CameraController::switchCameraView();
        vPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_V) == GLFW_RELEASE) {
        vPressed = false;
    }

    // Navigate calculated cameras
    static bool nPressed = false, mPressed = false;
    if (!g_appState.calculated_cameras.empty()) {
        if (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS && !nPressed) {
            CameraController::navigateCalculatedCameras(1);
            nPressed = true;
        }
        if (glfwGetKey(window, GLFW_KEY_M) == GLFW_RELEASE) {
            nPressed = false;
        }
        
        if (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS && !mPressed) {
            CameraController::navigateCalculatedCameras(-1);
            mPressed = true;
        }
        if (glfwGetKey(window, GLFW_KEY_N) == GLFW_RELEASE) {
            mPressed = false;
        }
    }

    // Lighting mode toggle
    static bool lPressed = false;
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS && !lPressed) {
        g_appState.lightingMode = !g_appState.lightingMode;
        lPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_RELEASE) {
        lPressed = false;
    }

    // Update window title after processing inputs/mode toggles
    updateWindowTitle(window);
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
    CameraController::mouseButtonCallback(window, button, action, mods);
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
