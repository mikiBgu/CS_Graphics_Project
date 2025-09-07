// ------------------------------ main.cpp ---------------------------------
// Stage A – dual‑viewport navigation with recording & screenshots.
// Single shader (basic.shader) with 'mode' uniform: 0=terrain,1=flat-color.
// ----------------------------------------------------------------------------

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>

#include "Shader.h"
#include "Camera.h"
#include "Dem.h"
#include "P3PSolver.h"

#include <iostream>
#include <vector>
#include <iomanip>

// --- add for Part D (2D feature matching) ---
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/features2d.hpp>
#include <opencv2/calib3d.hpp>


#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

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
} g_appState;

// Global SIFT detector (shared between indexing and matching functions)
static cv::Ptr<cv::SIFT> g_siftDetector = cv::SIFT::create(2000);

// Global FLANN matcher for floating-point descriptors (SIFT)
static cv::Ptr<cv::DescriptorMatcher> g_flannMatcher = cv::DescriptorMatcher::create(cv::DescriptorMatcher::FLANNBASED);

// ============================================================================
// FUNCTION DECLARATIONS
// ============================================================================
// Input handling
void processInput(GLFWwindow* window);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);

// Initialization
void initializeOpenGL();
void initializePickingFramebuffer();
void printControls();

// Rendering
void renderColorPickingPass(Shader& shader, const Dem& terrain);
void renderLeftViewport(Shader& shader, const Dem& terrain);
void renderRightViewport(Shader& shader, const Dem& terrain);
void renderFlightPath(Shader& shader, const glm::mat4& mvp);
void renderCalculatedPath(Shader& shader, const glm::mat4& mvp);
void drawPickedPoints(Shader& shader, const glm::mat4& mvp);
void drawCameraArrows(Shader& shader, const glm::mat4& mvp);

// Mesh generation
void createSphereMesh(std::vector<float>& vertices, std::vector<unsigned int>& indices, float radius = 2.0f, int sectors = 16, int stacks = 16);
void createArrowMesh(std::vector<float>& vertices, std::vector<unsigned int>& indices, float length = 20.0f);

// Camera operations
void resetCameras();
void calculateCameraPose();
void switchCameraView();
void navigateCalculatedCameras(int direction);

// Recording and playback
void toggleRecording();
void togglePlaybackMode();
void addCameraPosition();
void navigateRecordedPositions(int direction);

// Utility
void cleanup();

// OpenGL helpers
struct MeshBuffers {
    GLuint vao, vbo, ebo;
    size_t indexCount;
};
MeshBuffers createMeshBuffers(const std::vector<float>& vertices, const std::vector<unsigned int>& indices);
void deleteMeshBuffers(const MeshBuffers& buffers);

// Static mesh cache
struct StaticMeshCache {
    MeshBuffers sphere;
    MeshBuffers arrow;
    bool initialized = false;
};
void initializeStaticMeshes(StaticMeshCache& cache);
void cleanupStaticMeshes(StaticMeshCache& cache);

// Global static mesh cache
static StaticMeshCache g_meshCache;

// --- Part D: 2D feature matching (forward declarations)
cv::Mat CaptureRightViewportBGR();
glm::vec3 ReadWorldPosFromPicking(int u, int v);
void Feature2D_Toggle();
void Feature2D_ClearDB();
void Feature2D_IndexCurrentView(Shader& shader, const Dem& terrain);
void Feature2D_MatchAndSolve(Shader& shader, const Dem& terrain);
void GenerateAutomaticDataset(Shader& shader, const Dem& terrain);


// ============================================================================
// MESH GENERATION FUNCTIONS
// ============================================================================
void createSphereMesh(std::vector<float>& vertices, std::vector<unsigned int>& indices, float radius, int sectors, int stacks) {
    vertices.clear();
    indices.clear();
    
    // Generate vertices
    for (int i = 0; i <= stacks; ++i) {
        float stackAngle = M_PI / 2 - i * M_PI / stacks;
        float xy = radius * cosf(stackAngle);
        float z = radius * sinf(stackAngle);
        
        for (int j = 0; j <= sectors; ++j) {
            float sectorAngle = j * 2 * M_PI / sectors;
            float x = xy * cosf(sectorAngle);
            float y = xy * sinf(sectorAngle);
            
            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);
        }
    }
    
    // Generate indices
    for (int i = 0; i < stacks; ++i) {
        int k1 = i * (sectors + 1);
        int k2 = k1 + sectors + 1;
        
        for (int j = 0; j < sectors; ++j, ++k1, ++k2) {
            if (i != 0) {
                indices.push_back(k1);
                indices.push_back(k2);
                indices.push_back(k1 + 1);
            }
            
            if (i != (stacks - 1)) {
                indices.push_back(k1 + 1);
                indices.push_back(k2);
                indices.push_back(k2 + 1);
            }
        }
    }
}

void drawPickedPoints(Shader& shader, const glm::mat4& mvp) {
    if (g_appState.pickedPoints.empty()) return;
    
    // Draw each picked point using cached sphere mesh
    glBindVertexArray(g_meshCache.sphere.vao);
    shader.Bind();
    shader.SetUniform1i("mode", 1);
    
    for (const auto& point : g_appState.pickedPoints) {
        shader.SetUniform4f("u_Color", glm::vec4(point.color, 1.0f));
        glm::mat4 model = glm::translate(glm::mat4(1.0f), point.worldPosition);
        shader.SetUniformMat4f("u_MVP", mvp * model);
        glDrawElements(GL_TRIANGLES, g_meshCache.sphere.indexCount, GL_UNSIGNED_INT, 0);
    }
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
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

void createArrowMesh(std::vector<float>& vertices, std::vector<unsigned int>& indices, float length) {
    vertices.clear();
    indices.clear();
    
    // Arrow shaft (cylinder)
    const int segments = 8;
    const float radius = length * 0.05f;
    const float shaftLength = length * 0.7f;
    
    // Create cylinder vertices
    for (int i = 0; i <= segments; i++) {
        float angle = static_cast<float>(i) / segments * 2.0f * M_PI;
        float x = cos(angle) * radius;
        float y = sin(angle) * radius;
        
        // Start of cylinder
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(0.0f);
        
        // End of cylinder
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(-shaftLength);
    }
    
    // Create cylinder indices
    for (int i = 0; i < segments; i++) {
        int base = i * 2;
        // First triangle
        indices.push_back(base);
        indices.push_back(base + 1);
        indices.push_back(base + 2);
        // Second triangle
        indices.push_back(base + 1);
        indices.push_back(base + 3);
        indices.push_back(base + 2);
    }
    
    // Arrow head (cone)
    const float coneRadius = length * 0.1f;
    const int coneSegments = 8;
    
    // Cone tip
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(-length);
    
    // Create cone base vertices
    for (int i = 0; i < coneSegments; i++) {
        float angle = static_cast<float>(i) / coneSegments * 2.0f * M_PI;
        float x = cos(angle) * coneRadius;
        float y = sin(angle) * coneRadius;
        
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(-shaftLength);
    }
    
    // Create cone indices
    int coneTipIndex = vertices.size() / 3 - coneSegments - 1;
    for (int i = 0; i < coneSegments; i++) {
        indices.push_back(coneTipIndex);
        indices.push_back(coneTipIndex + 1 + i);
        indices.push_back(coneTipIndex + 1 + ((i + 1) % coneSegments));
    }
}

void drawCameraArrows(Shader& shader, const glm::mat4& mvp) {
    // Draw real camera arrow (red) using cached arrow mesh
    glBindVertexArray(g_meshCache.arrow.vao);
    shader.Bind();
    shader.SetUniform1i("mode", 1);
    shader.SetUniform4f("u_Color", glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
    
    glm::mat4 modelReal = glm::translate(glm::mat4(1.0f), g_appState.camera_view.m_Position);
    modelReal = modelReal * glm::mat4(glm::quatLookAt(g_appState.camera_view.m_Orientation, glm::vec3(0.0f, 1.0f, 0.0f)));
    shader.SetUniformMat4f("u_MVP", mvp * modelReal);
    glDrawElements(GL_TRIANGLES, g_meshCache.arrow.indexCount, GL_UNSIGNED_INT, 0);
    
    // Draw all calculated camera arrows (green)
    for (size_t i = 0; i < g_appState.calculated_cameras.size(); ++i) {
        // Make current calculated camera slightly brighter
        if (i == g_appState.currentCalculatedIndex) {
            shader.SetUniform4f("u_Color", glm::vec4(0.0f, 1.0f, 0.0f, 1.0f));  // Bright green
        } else {
            shader.SetUniform4f("u_Color", glm::vec4(0.0f, 0.7f, 0.0f, 0.8f));  // Dimmed green
        }
        
        glm::mat4 modelCalc = glm::translate(glm::mat4(1.0f), g_appState.calculated_cameras[i].m_Position);
        modelCalc = modelCalc * glm::mat4(glm::quatLookAt(g_appState.calculated_cameras[i].m_Orientation, glm::vec3(0.0f, 1.0f, 0.0f)));
        shader.SetUniformMat4f("u_MVP", mvp * modelCalc);
        glDrawElements(GL_TRIANGLES, g_meshCache.arrow.indexCount, GL_UNSIGNED_INT, 0);
    }
}

// ============================================================================
// MAIN FUNCTION
// ============================================================================
int main() {
    // Initialize GLFW and OpenGL
    if (!glfwInit()) {
        std::cerr << "GLFW initialization failed" << std::endl;
        return -1;
    }
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    
    GLFWwindow* window = glfwCreateWindow(
        Constants::SCREEN_WIDTH, 
        Constants::SCREEN_HEIGHT, 
        "DEM Navigation", 
        nullptr, 
        nullptr
    );
    
    if (!window) {
        std::cerr << "Window creation failed" << std::endl;
        glfwTerminate();
        return -1;
    }
    
    glfwMakeContextCurrent(window);
    
    // Set callbacks
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    
    // Initialize GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "GLAD initialization failed" << std::endl;
        return -1;
    }
    
    initializeOpenGL();
    initializePickingFramebuffer();
    initializeStaticMeshes(g_meshCache);
    printControls();
    
    // Load resources
    Shader shader("res/shaders/basic.shader");
    Dem terrain("res/dems/World_Elevation_Map_8_bit_(World_Height_map)_(alterative_version).png");

    // Main rendering loop
    while (!glfwWindowShouldClose(window)) {
        // Update timing
        float now = static_cast<float>(glfwGetTime());
        g_appState.deltaTime = now - g_appState.lastFrame;
        g_appState.lastFrame = now;
        
        processInput(window);
        
        // Color picking pass (if enabled)
        if (g_appState.colorPickingMode) {
            renderColorPickingPass(shader, terrain);
        }
        
        // Regular rendering
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        // Render left viewport (global view)
        renderLeftViewport(shader, terrain);
        
        // Render right viewport (first-person view)
        renderRightViewport(shader, terrain);

        // --- Part D: deferred jobs at end of frame ---
        if (g_appState.feature2d.enabled) {
            if (g_appState.feature2d.requestIndexSnapshot) {
                renderColorPickingPass(shader, terrain);              // needed for 3D mapping
                Feature2D_IndexCurrentView(shader, terrain);
                g_appState.feature2d.requestIndexSnapshot = false;
            }
            if (g_appState.feature2d.requestMatchNow) {
                renderColorPickingPass(shader, terrain);              // needed for 3D mapping
                Feature2D_MatchAndSolve(shader, terrain);             // <-- this pushes the camera
                g_appState.feature2d.requestMatchNow = false;
            }
            if (g_appState.feature2d.requestGenerateDataset) {
                GenerateAutomaticDataset(shader, terrain);            // <-- generate automatic dataset
                g_appState.feature2d.requestGenerateDataset = false;
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
        
        // Record flight path if recording is enabled
        if (g_appState.recording) {
            g_appState.flightPath.push_back({
                g_appState.camera_view.m_Position, 
                glm::quat_cast(g_appState.camera_view.GetViewMatrix())
            });
        }
    }

    // Cleanup
    cleanupStaticMeshes(g_meshCache);
    cleanup();
    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow* window) {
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
// CAMERA AND APPLICATION CONTROL FUNCTIONS
// ============================================================================
void toggleRecording() {
    g_appState.recording = !g_appState.recording;
    if (g_appState.recording) {
        g_appState.flightPath.clear();
        g_appState.cameraPositions.clear();
        std::cout << "Recording started" << std::endl;
    } else {
        std::cout << "Recording stopped" << std::endl;
    }
}

void togglePlaybackMode() {
    g_appState.playbackMode = !g_appState.playbackMode;
    if (g_appState.playbackMode) {
        g_appState.recording = false; // Disable recording when entering playback
        std::cout << "Playback mode enabled" << std::endl;
    } else {
        std::cout << "Playback mode disabled" << std::endl;
    }
}

void addCameraPosition() {
    // Add to path for visualization
    g_appState.flightPath.push_back({
        g_appState.camera_view.m_Position, 
        glm::quat_cast(g_appState.camera_view.GetViewMatrix())
    });
    
    // Add to camera positions for playback
    CameraPosition newPos;
    newPos.position = g_appState.camera_view.m_Position;
    newPos.orientation = g_appState.camera_view.m_Orientation;
    newPos.yaw = g_appState.camera_view.yaw;
    newPos.pitch = g_appState.camera_view.pitch;
    g_appState.cameraPositions.push_back(newPos);
    
    g_appState.currentPositionIndex = g_appState.cameraPositions.size() - 1;
    std::cout << "Added camera position " << g_appState.currentPositionIndex + 1 << std::endl;
}

void navigateRecordedPositions(int direction) {
    if (g_appState.cameraPositions.empty()) return;
    
    if (direction > 0 && g_appState.currentPositionIndex < g_appState.cameraPositions.size() - 1) {
        g_appState.currentPositionIndex++;
    } else if (direction < 0 && g_appState.currentPositionIndex > 0) {
        g_appState.currentPositionIndex--;
    } else {
        return; // No change needed
    }
    
    // Update camera to selected position
    const CameraPosition& pos = g_appState.cameraPositions[g_appState.currentPositionIndex];
    g_appState.camera_view.m_Position = pos.position;
    g_appState.camera_view.m_Orientation = pos.orientation;
    g_appState.camera_view.yaw = pos.yaw;
    g_appState.camera_view.pitch = pos.pitch;
    g_appState.camera_view.UpdateView();
    
    std::cout << "Navigated to position " << g_appState.currentPositionIndex + 1 << " of " << g_appState.cameraPositions.size() << std::endl;
}

void calculateCameraPose() {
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
    auto solutions = P3PSolver::SolveEPNP(points3D, points2D, fov);
    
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

void resetCameras() {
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

void switchCameraView() {
    g_appState.viewingCalculatedCamera = !g_appState.viewingCalculatedCamera;
    if (g_appState.viewingCalculatedCamera && g_appState.calculated_cameras.empty()) {
        g_appState.viewingCalculatedCamera = false;
        std::cout << "No calculated cameras available" << std::endl;
    } else {
        std::cout << (g_appState.viewingCalculatedCamera ? "Viewing calculated camera" : "Viewing true camera") << std::endl;
    }
}

void navigateCalculatedCameras(int direction) {
    if (g_appState.calculated_cameras.empty()) return;
    
    if (direction > 0) {
        g_appState.currentCalculatedIndex = (g_appState.currentCalculatedIndex + 1) % g_appState.calculated_cameras.size();
    } else {
        g_appState.currentCalculatedIndex = (g_appState.currentCalculatedIndex - 1 + g_appState.calculated_cameras.size()) % g_appState.calculated_cameras.size();
    }
    
    std::cout << "Viewing calculated camera " << g_appState.currentCalculatedIndex + 1 
              << " of " << g_appState.calculated_cameras.size() << std::endl;
}

// ============================================================================
// INPUT CALLBACK FUNCTIONS
// ============================================================================
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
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

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    g_appState.activeCam->ProcessMouseScroll(static_cast<float>(yoffset));
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

// ============================================================================
// INITIALIZATION FUNCTIONS
// ============================================================================
void initializeOpenGL() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void initializePickingFramebuffer() {
    // Create and bind the framebuffer
    glGenFramebuffers(1, &g_appState.pickingFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, g_appState.pickingFBO);

    // Create the texture for color picking
    glGenTextures(1, &g_appState.pickingTexture);
    glBindTexture(GL_TEXTURE_2D, g_appState.pickingTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_appState.pickingTexture, 0);

    // Create and attach depth buffer
    glGenRenderbuffers(1, &g_appState.pickingDepthBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, g_appState.pickingDepthBuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, g_appState.pickingDepthBuffer);

    // Check if framebuffer is complete
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer is not complete!" << std::endl;
    }

    // Unbind the framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// ============================================================================
// PART D: 2D FEATURE MATCHING IMPLEMENTATION
// ============================================================================

cv::Mat CaptureRightViewportBGR() {
    // Read the right half of the default framebuffer into a BGR cv::Mat (top-left origin)
    int x = static_cast<int>(Constants::SCREEN_WIDTH / 2);
    int y = 0;
    int w = static_cast<int>(Constants::SCREEN_WIDTH / 2);
    int h = static_cast<int>(Constants::SCREEN_HEIGHT);

    std::vector<unsigned char> buffer(static_cast<size_t>(w) * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(x, y, w, h, GL_RGB, GL_UNSIGNED_BYTE, buffer.data());

    cv::Mat rgb(h, w, CV_8UC3, buffer.data());
    cv::Mat bgr;
    cv::cvtColor(rgb, bgr, cv::COLOR_RGB2BGR);
    cv::flip(bgr, bgr, 0); // OpenGL origin bottom-left -> OpenCV top-left
    return bgr.clone();     // own its data
}

glm::vec3 ReadWorldPosFromPicking(int u, int vBottomLeft) {
    // Note: picking FBO is rendered with viewport size (SCREEN_WIDTH/2 x SCREEN_HEIGHT)
    // and origin (0,0) at bottom-left of the right viewport (same coordinates we use).
    glBindFramebuffer(GL_READ_FRAMEBUFFER, g_appState.pickingFBO);
    float px[4] = {0,0,0,0};
    glReadPixels(u, vBottomLeft, 1, 1, GL_RGBA, GL_FLOAT, px);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);

    // Decode world position from color (your mouse picking uses this exact mapping) :contentReference[oaicite:11]{index=11}
    return glm::vec3(
        px[0] * 2000.0f - 1000.0f,
        px[1] * 2000.0f - 1000.0f,
        px[2] * 2000.0f - 1000.0f
    );
}

void Feature2D_Toggle() {
    g_appState.feature2d.enabled = !g_appState.feature2d.enabled;
    std::cout << (g_appState.feature2d.enabled ? "[Feature2D] Enabled" : "[Feature2D] Disabled") << std::endl;
}

void Feature2D_ClearDB() {
    g_appState.feature2d.db.clear();
    std::cout << "[Feature2D] Cleared database" << std::endl;
}

static void BuildCameraFromSolutionAndPush(const P3PSolver::Solution& solution) {
    // Same recipe as calculateCameraPose() creates a Camera from pose (position + quaternion) :contentReference[oaicite:12]{index=12}
    Camera cam(Constants::DEFAULT_VIEW_POSITION, Constants::DEFAULT_UP_VECTOR,
               Constants::DEFAULT_YAW, Constants::DEFAULT_PITCH);
    cam.m_Position = solution.position;

    glm::mat4 R = glm::mat4_cast(solution.rotation);
    cam.m_Orientation = glm::normalize(glm::vec3(-R[0][2], -R[1][2], -R[2][2]));
    cam.pitch = glm::degrees(asinf(cam.m_Orientation.y));
    float cp = cosf(glm::radians(cam.pitch));
    cam.yaw = (cp > 0.001f) ? glm::degrees(atan2f(cam.m_Orientation.z, cam.m_Orientation.x)) : 0.0f;
    cam.UpdateView();

    g_appState.calculated_cameras.push_back(cam);
    g_appState.currentCalculatedIndex = g_appState.calculated_cameras.size() - 1;

}

void Feature2D_IndexCurrentView(Shader& /*shader*/, const Dem& /*terrain*/) {
    //std::cout << "[Feature2D] Starting indexing process..." << std::endl;
    
    // 1) Capture right viewport
    cv::Mat img = CaptureRightViewportBGR();
    //std::cout << "[Feature2D] Captured image: " << img.cols << "x" << img.rows << std::endl;

    // 2) Detect and describe features using global SIFT detector
    FeatureKeyframe kf;
    g_siftDetector->detectAndCompute(img, cv::noArray(), kf.keypoints, kf.descriptors);
    //std::cout << "[Feature2D] Detected " << kf.keypoints.size() << " keypoints" << std::endl;
    
    // Previous ORB implementation (binary descriptors)
    // static cv::Ptr<cv::ORB> orb = cv::ORB::create(2000);
    // FeatureKeyframe kf;
    // orb->detectAndCompute(img, cv::noArray(), kf.keypoints, kf.descriptors);

    if (kf.keypoints.size() < 8 || kf.descriptors.empty()) {
        //std::cout << "[Feature2D] Not enough features to index (" << kf.keypoints.size() << ")" << std::endl;
        return;
    }

    // 3) Map each keypoint to 3D using the picking FBO (per PDF: map features to 3D via picking). :contentReference[oaicite:13]{index=13}
    kf.keypointWorld.resize(kf.keypoints.size(), glm::vec3(0));
    for (size_t i = 0; i < kf.keypoints.size(); ++i) {
        int u = static_cast<int>(std::round(kf.keypoints[i].pt.x));                   // [0..SCREEN_WIDTH/2)
        int vTop = static_cast<int>(std::round(kf.keypoints[i].pt.y));                // OpenCV top-left origin
        int vBottomLeft = static_cast<int>(Constants::SCREEN_HEIGHT) - vTop;          // convert to picking coords
        if (u >= 0 && u < static_cast<int>(Constants::SCREEN_WIDTH/2) &&
            vBottomLeft >= 0 && vBottomLeft < static_cast<int>(Constants::SCREEN_HEIGHT)) {
            kf.keypointWorld[i] = ReadWorldPosFromPicking(u, vBottomLeft);
        }
    }

    g_appState.feature2d.db.push_back(std::move(kf));
    //std::cout << "[Feature2D] Indexed view #" << g_appState.feature2d.db.size()
              //<< " (features=" << g_appState.feature2d.db.back().keypoints.size() << ")" << std::endl;
}

void Feature2D_MatchAndSolve(Shader& /*shader*/, const Dem& /*terrain*/) {
    if (g_appState.feature2d.db.empty()) {
        std::cout << "[Feature2D] No reference views indexed. Press 'I' first." << std::endl;
        return;
    }

    // A) Detect on current view using global SIFT detector
    cv::Mat img = CaptureRightViewportBGR();
    std::vector<cv::KeyPoint> qKpts;
    cv::Mat qDesc;
    g_siftDetector->detectAndCompute(img, cv::noArray(), qKpts, qDesc);
    
    // Previous ORB implementation (binary descriptors) with BruteForce matcher
    // static cv::Ptr<cv::ORB> orb = cv::ORB::create(2000);
    // std::vector<cv::KeyPoint> qKpts;
    // cv::Mat qDesc;
    // orb->detectAndCompute(img, cv::noArray(), qKpts, qDesc);
    
    if (qKpts.size() < 8 || qDesc.empty()) {
        std::cout << "[Feature2D] Not enough features in current view (" << qKpts.size() << ")" << std::endl;
        return;
    }

    // B) For each reference keyframe: FLANN+ratio -> RANSAC inliers -> build 3D-2D and evaluate
    // Using global FLANN matcher for SIFT floating-point descriptors
    std::cout << "[Feature2D] Using FLANN matcher for floating-point descriptors" << std::endl;
    size_t bestRef = SIZE_MAX;
    std::vector<glm::vec3> bestPts3D;
    std::vector<glm::vec2> bestPts2D;
    float bestError = std::numeric_limits<float>::infinity();
    P3PSolver::Solution bestSol{};

    for (size_t r = 0; r < g_appState.feature2d.db.size(); ++r) {
        const FeatureKeyframe& ref = g_appState.feature2d.db[r];
        if (ref.descriptors.empty()) continue;

        // knn + ratio test using global FLANN matcher
        std::vector<std::vector<cv::DMatch>> knn;
        g_flannMatcher->knnMatch(qDesc, ref.descriptors, knn, 2);
        std::vector<cv::DMatch> good;
        for (auto& pair : knn) {
            if (pair.size() == 2 && pair[0].distance < 0.75f * pair[1].distance) good.push_back(pair[0]);
        }
        if (good.size() < 8) continue;

        // RANSAC (2D-2D) to cull outliers
        std::vector<cv::Point2f> qPts, rPts;
        qPts.reserve(good.size()); rPts.reserve(good.size());
        for (auto& m : good) {
            qPts.emplace_back(qKpts[m.queryIdx].pt);
            rPts.emplace_back(ref.keypoints[m.trainIdx].pt);
        }
        cv::Mat inlierMask;
        if (qPts.size() >= 8) {
            cv::findFundamentalMat(qPts, rPts, cv::FM_RANSAC, 3.0, 0.99, inlierMask);
        } else {
            inlierMask = cv::Mat::ones((int)qPts.size(), 1, CV_8U);
        }

        // Build 3D-2D correspondences (use only inliers)
        std::vector<glm::vec3> pts3D;
        std::vector<glm::vec2> pts2D;   // viewport coords bottom-left origin
        for (int i = 0; i < (int)good.size(); ++i) {
            if (!inlierMask.empty() && !inlierMask.at<uchar>(i)) continue;
            const auto& m = good[i];

            // 3D from reference
            glm::vec3 P = ref.keypointWorld[m.trainIdx];
            if (!std::isfinite(P.x) || !std::isfinite(P.y) || !std::isfinite(P.z)) continue;

            // 2D from current (convert OpenCV top-left to viewport bottom-left)
            float u = qKpts[m.queryIdx].pt.x;
            float v = static_cast<float>(Constants::SCREEN_HEIGHT) - qKpts[m.queryIdx].pt.y;

            // validate within viewport bounds (half width)
            if (u < 0 || u >= (float)(Constants::SCREEN_WIDTH/2) || v < 0 || v >= (float)Constants::SCREEN_HEIGHT) continue;

            pts3D.push_back(P);
            pts2D.emplace_back(u, v);
        }

        if (pts3D.size() < 4) continue;

        // EPnP (same intrinsics convention as your solver: viewport width=640, height=720) :contentReference[oaicite:14]{index=14}
        float fovRadians = glm::radians(g_appState.camera_view.Zoom);
        auto sols = P3PSolver::SolveEPNP(pts3D, pts2D, fovRadians);
        if (sols.empty()) continue;

        // pick first (your solver returns one) and use its reprojection error
        const auto& sol = sols[0];
        if (sol.error < bestError) {
            bestError = sol.error;
            bestRef = r;
            bestPts3D = std::move(pts3D);
            bestPts2D = std::move(pts2D);
            bestSol = sol;
        }
    }

        // after we've found bestRef / bestSol
        if (bestRef == SIZE_MAX) {
            std::cout << "[Feature2D] No viable matches/inliers found." << std::endl;
            return;
        }

        // --- NEW: quality gate ---
        const int   MIN_INLIERS = 30;        // tune: 20–40 is typical
        const float MAX_MSE     = 3000.0f;   // mean squared px error (since ComputeError returns MSE)
        if ((int)bestPts3D.size() < MIN_INLIERS || bestError > MAX_MSE) {
            std::cout << "[Feature2D] Rejected pose (inliers=" << bestPts3D.size()
                    << ", mse=" << bestError << ")" << std::endl;
            return;
        }

        BuildCameraFromSolutionAndPush(bestSol);
        float rms = std::sqrt(bestError);
        std::cout << "[Feature2D] Pose from features added (ref #" << (bestRef+1)
                << ", inliers=" << bestPts3D.size()
                << ", rmsErr=" << rms << " px)" << std::endl;

}

void GenerateAutomaticDataset(Shader& shader, const Dem& terrain) {
    std::cout << "[AutoDataset] Starting comprehensive dataset generation..." << std::endl;
    
    // Clear existing database first
    Feature2D_ClearDB();
    
    // Save current camera state
    Camera originalCamera = g_appState.camera_view;
    
    // Grid traversal parameters
    const float TERRAIN_MIN = -1024.0f;    // Terrain bounds
    const float TERRAIN_MAX = 1024.0f;
    const float XZ_STEP = 200.0f;          // Step size for X and Z (every 200 units)
    const float Y_MIN = 200.0f;            // Minimum height
    const float Y_MAX = 1000.0f;           // Maximum height  
    const float Y_STEP = 200.0f;           // Height step (every 200 units)
    
    // Calculate total number of positions for progress reporting
    int xSteps = static_cast<int>((TERRAIN_MAX - TERRAIN_MIN) / XZ_STEP) + 1;
    int zSteps = static_cast<int>((TERRAIN_MAX - TERRAIN_MIN) / XZ_STEP) + 1;
    int ySteps = static_cast<int>((Y_MAX - Y_MIN) / Y_STEP) + 1;
    int totalPositions = xSteps * zSteps * ySteps;
    int currentPosition = 0;
    
    std::cout << "[AutoDataset] Will generate " << totalPositions << " views across " 
              << xSteps << "x" << zSteps << " grid at " << ySteps << " height levels" << std::endl;
    
    // Traverse the grid
    for (float y = Y_MIN; y <= Y_MAX; y += Y_STEP) {
        for (float x = TERRAIN_MIN; x <= TERRAIN_MAX; x += XZ_STEP) {
            for (float z = TERRAIN_MIN; z <= TERRAIN_MAX; z += XZ_STEP) {
                currentPosition++;
                
                // Progress reporting every 10 positions
                if (currentPosition % 10 == 0 || currentPosition == totalPositions) {
                    std::cout << "[AutoDataset] Progress: " << currentPosition << "/" << totalPositions 
                              << " (" << (currentPosition * 100 / totalPositions) << "%)" << std::endl;
                }
                
                // Set camera position
                g_appState.camera_view.m_Position = glm::vec3(x, y, z);
                
                // Generate multiple orientations at each position for better coverage
                float yawAngles[] = {0.0f, 90.0f, 180.0f, 270.0f};  // 4 cardinal directions
                float pitchAngles[] = {-30.0f, -10.0f, 10.0f};      // 3 pitch angles
                
                for (float yaw : yawAngles) {
                    for (float pitch : pitchAngles) {
                        // Set camera orientation
                        g_appState.camera_view.yaw = yaw;
                        g_appState.camera_view.pitch = pitch;
                        g_appState.camera_view.UpdateView();
                        
                        // Force a render to update the framebuffer
                        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
                        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                        
                        // Render right viewport (this is what gets captured)
                        glViewport(Constants::SCREEN_WIDTH / 2, 0, Constants::SCREEN_WIDTH / 2, Constants::SCREEN_HEIGHT);
                        shader.Bind();
                        
                        glm::mat4 projR = glm::perspective(
                            glm::radians(g_appState.camera_view.Zoom), 
                            Constants::VIEWPORT_ASPECT_RATIO, 
                            Constants::CAMERA_NEAR_PLANE, 
                            Constants::CAMERA_FAR_PLANE
                        );
                        glm::mat4 viewR = g_appState.camera_view.GetViewMatrix();
                        shader.SetUniformMat4f("u_MVP", projR * viewR);
                        shader.SetUniform1i("mode", 0);  // Normal terrain mode
                        terrain.Draw(shader);
                        
                        // Render color picking pass (needed for 3D mapping)
                        renderColorPickingPass(shader, terrain);
                        
                        // Index this view (same as pressing 'I')
                        Feature2D_IndexCurrentView(shader, terrain);
                        
                        // Small delay to ensure rendering is complete
                        glFinish();
                    }
                }
            }
        }
    }
    
    // Restore original camera state
    g_appState.camera_view = originalCamera;
    
    std::cout << "[AutoDataset] Comprehensive dataset generation complete!" << std::endl;
    std::cout << "[AutoDataset] Generated " << g_appState.feature2d.db.size() << " reference views from " 
              << totalPositions << " positions with multiple orientations." << std::endl;
    std::cout << "[AutoDataset] You can now move around and press 'B' while recording to test feature matching." << std::endl;
}


void printControls() {
    std::cout << "Controls:" << std::endl;
    std::cout << "  Tab: Switch active camera" << std::endl;
    std::cout << "  WASD: Move camera" << std::endl;
    std::cout << "  R: Toggle recording" << std::endl;
    std::cout << "  Ctrl+R: Toggle playback mode" << std::endl;
    std::cout << "  B: Add position (while recording)" << std::endl;
    // --- Part D keys ---
    std::cout << "  F: Toggle 2D Feature Matching mode" << std::endl;
    std::cout << "  I: Index current camera view (build 2D->3D feature map)" << std::endl;
    std::cout << "  K: Clear indexed feature database" << std::endl;
    std::cout << "  G: Generate comprehensive dataset (grid traversal with multiple orientations)" << std::endl;
    // On B (while recording) we also compute pose via feature matching (true vs computed).  // per PDF D. :contentReference[oaicite:6]{index=6}
    std::cout << "  P: Toggle point picking mode" << std::endl;
    std::cout << "  C: Calculate camera pose from picked points" << std::endl;
    std::cout << "  X: Clear picked points" << std::endl;
    std::cout << "  Q: Reset everything" << std::endl;
    std::cout << "  V: Toggle true/calculated camera view" << std::endl;
    std::cout << "  N/M: Navigate calculated cameras" << std::endl;
    std::cout << "  Space: Toggle wireframe" << std::endl;
    std::cout << "  Esc: Exit" << std::endl;
}

// ============================================================================
// RENDERING FUNCTIONS
// ============================================================================
void renderColorPickingPass(Shader& shader, const Dem& terrain) {
    // First pass: Render to picking framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, g_appState.pickingFBO);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Render right viewport only for picking
    glViewport(0, 0, Constants::SCREEN_WIDTH / 2, Constants::SCREEN_HEIGHT);
    shader.Bind();
    shader.SetUniform1i("mode", 2);  // Color picking mode
    
    glm::mat4 projR = glm::perspective(
        glm::radians(g_appState.camera_view.Zoom), 
        Constants::VIEWPORT_ASPECT_RATIO, 
        Constants::CAMERA_NEAR_PLANE, 
        Constants::CAMERA_FAR_PLANE
    );
    glm::mat4 viewR = g_appState.camera_view.GetViewMatrix();
    shader.SetUniformMat4f("u_MVP", projR * viewR);
    terrain.Draw(shader);

    // Switch back to default framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void renderLeftViewport(Shader& shader, const Dem& terrain) {
    glViewport(0, 0, Constants::SCREEN_WIDTH / 2, Constants::SCREEN_HEIGHT);
    shader.Bind();
    
    // Terrain pass
    shader.SetUniform1i("mode", 0);
    glm::mat4 projL = glm::perspective(
        glm::radians(g_appState.camera_global.Zoom), 
        Constants::VIEWPORT_ASPECT_RATIO, 
        Constants::CAMERA_NEAR_PLANE, 
        Constants::CAMERA_FAR_PLANE
    );
    glm::mat4 viewL = g_appState.camera_global.GetViewMatrix();
    glm::mat4 mvpL = projL * viewL;
    shader.SetUniformMat4f("u_MVP", mvpL);
    terrain.Draw(shader);
    
    // Flight path pass
    renderFlightPath(shader, mvpL);

    // NEW: calculated (green) path
    renderCalculatedPath(shader, mvpL);

    
    // Draw picked points in left viewport
    drawPickedPoints(shader, mvpL);

    // Draw camera arrows in left viewport
    drawCameraArrows(shader, mvpL);
}

void renderRightViewport(Shader& shader, const Dem& terrain) {
    glViewport(Constants::SCREEN_WIDTH / 2, 0, Constants::SCREEN_WIDTH / 2, Constants::SCREEN_HEIGHT);
    shader.Bind();
    
    // Choose which camera to use for the right viewport
    Camera* rightViewCamera = &g_appState.camera_view;
    if (g_appState.viewingCalculatedCamera && 
        !g_appState.calculated_cameras.empty() && 
        g_appState.currentCalculatedIndex < g_appState.calculated_cameras.size()) {
        rightViewCamera = &g_appState.calculated_cameras[g_appState.currentCalculatedIndex];
    }
    
    // Draw terrain with selected camera view
    glm::mat4 projR = glm::perspective(
        glm::radians(rightViewCamera->Zoom), 
        Constants::VIEWPORT_ASPECT_RATIO, 
        Constants::CAMERA_NEAR_PLANE, 
        Constants::CAMERA_FAR_PLANE
    );
    glm::mat4 viewR = rightViewCamera->GetViewMatrix();
    glm::mat4 mvpR = projR * viewR;
    shader.SetUniformMat4f("u_MVP", mvpR);
    shader.SetUniform1i("mode", 0);  // Normal terrain mode
    terrain.Draw(shader);

    // If we're viewing calculated camera and want to show comparison, draw true camera view as overlay
    if (g_appState.viewingCalculatedCamera && g_appState.showCalculatedView) {
        // Enable blending
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        
        // Draw terrain with true camera view as overlay
        glm::mat4 viewTrue = g_appState.camera_view.GetViewMatrix();
        shader.SetUniformMat4f("u_MVP", projR * viewTrue);
        shader.SetUniform1i("mode", 0);
        shader.SetUniform4f("u_Color", glm::vec4(1.0f, 0.0f, 0.0f, 0.3f));  // Semi-transparent red
        terrain.Draw(shader);
        
        // Disable blending
        glDisable(GL_BLEND);
    }

    // Draw all picked points
    drawPickedPoints(shader, mvpR);
}

void renderFlightPath(Shader& shader, const glm::mat4& mvp) {
    if (g_appState.flightPath.empty()) return;
    
    std::vector<glm::vec3> points;
    for (const auto& pose : g_appState.flightPath) {
        points.push_back(pose.position);
    }
    
    GLuint pathVAO, pathVBO;
    glGenVertexArrays(1, &pathVAO);
    glGenBuffers(1, &pathVBO);
    glBindVertexArray(pathVAO);
    glBindBuffer(GL_ARRAY_BUFFER, pathVBO);
    glBufferData(GL_ARRAY_BUFFER, points.size() * sizeof(glm::vec3), points.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
    
    glDisable(GL_DEPTH_TEST);
    shader.Bind();
    shader.SetUniform1i("mode", 1);
    shader.SetUniform4f("u_Color", glm::vec4(1.0f, 1.0f, 0.0f, 1.0f));
    shader.SetUniformMat4f("u_MVP", mvp);
    glDrawArrays(GL_LINE_STRIP, 0, points.size());
    glEnable(GL_DEPTH_TEST);
    
    glDeleteBuffers(1, &pathVBO);
    glDeleteVertexArrays(1, &pathVAO);
}

void renderCalculatedPath(Shader& shader, const glm::mat4& mvp) {
    if (g_appState.calculated_cameras.size() < 2) return;

    std::vector<glm::vec3> pts;
    pts.reserve(g_appState.calculated_cameras.size());
    for (const auto& cam : g_appState.calculated_cameras) {
        pts.push_back(cam.m_Position);
    }

    GLuint vao=0, vbo=0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, pts.size()*sizeof(glm::vec3), pts.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

    shader.Bind();
    shader.SetUniformMat4f("u_MVP", mvp);
    shader.SetUniform1i("mode", 1);                      // “solid color” mode like other helpers
    shader.SetUniform4f("u_Color", {0.0f, 1.0f, 0.0f, 1.0f});  // GREEN

    glLineWidth(2.0f);
    glDrawArrays(GL_LINE_STRIP, 0, (GLsizei)pts.size());
    glLineWidth(1.0f);

    glDisableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}


// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================
MeshBuffers createMeshBuffers(const std::vector<float>& vertices, const std::vector<unsigned int>& indices) {
    MeshBuffers buffers;
    buffers.indexCount = indices.size();
    
    glGenVertexArrays(1, &buffers.vao);
    glGenBuffers(1, &buffers.vbo);
    glGenBuffers(1, &buffers.ebo);
    
    glBindVertexArray(buffers.vao);
    glBindBuffer(GL_ARRAY_BUFFER, buffers.vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
    
    return buffers;
}

void initializeStaticMeshes(StaticMeshCache& cache) {
    if (cache.initialized) return;
    
    // Create sphere mesh
    std::vector<float> sphereVertices;
    std::vector<unsigned int> sphereIndices;
    createSphereMesh(sphereVertices, sphereIndices);
    cache.sphere = createMeshBuffers(sphereVertices, sphereIndices);
    
    // Create arrow mesh
    std::vector<float> arrowVertices;
    std::vector<unsigned int> arrowIndices;
    createArrowMesh(arrowVertices, arrowIndices);
    cache.arrow = createMeshBuffers(arrowVertices, arrowIndices);
    
    cache.initialized = true;
}

void cleanupStaticMeshes(StaticMeshCache& cache) {
    if (!cache.initialized) return;
    
    deleteMeshBuffers(cache.sphere);
    deleteMeshBuffers(cache.arrow);
    cache.initialized = false;
}

void deleteMeshBuffers(const MeshBuffers& buffers) {
    glDeleteBuffers(1, &buffers.ebo);
    glDeleteBuffers(1, &buffers.vbo);
    glDeleteVertexArrays(1, &buffers.vao);
}

void cleanup() {
    // Clean up picking framebuffer resources
    glDeleteFramebuffers(1, &g_appState.pickingFBO);
    glDeleteTextures(1, &g_appState.pickingTexture);
    glDeleteRenderbuffers(1, &g_appState.pickingDepthBuffer);
}



