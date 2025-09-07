#include "Application.h"
#include "ApplicationState.h"
#include "InputHandler.h"
#include "Renderer.h"
#include "MeshManager.h"
#include "CameraController.h"
#include "RecordingManager.h"
#include "Feature2DManager.h"
#include <iostream>

// Global mesh cache
StaticMeshCache g_meshCache;

Application::Application() 
    : m_window(nullptr), m_shader(nullptr), m_terrain(nullptr) {
}

Application::~Application() {
    cleanup();
}

int Application::run() {
    if (!initializeWindow()) {
        return -1;
    }
    
    if (!initializeOpenGL()) {
        return -1;
    }
    
    initializeResources();
    
    // Main rendering loop
    while (!glfwWindowShouldClose(m_window)) {
        processFrame();
    }
    
    return 0;
}

bool Application::initializeWindow() {
    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "GLFW initialization failed" << std::endl;
        return false;
    }
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    
    m_window = glfwCreateWindow(
        Constants::SCREEN_WIDTH, 
        Constants::SCREEN_HEIGHT, 
        "DEM Navigation", 
        nullptr, 
        nullptr
    );
    
    if (!m_window) {
        std::cerr << "Window creation failed" << std::endl;
        glfwTerminate();
        return false;
    }
    
    glfwMakeContextCurrent(m_window);
    
    // Set callbacks
    InputHandler::setupCallbacks(m_window);
    CameraController::setupMouseCallback(m_window);
    glfwSetInputMode(m_window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    
    return true;
}

bool Application::initializeOpenGL() {
    // Initialize GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "GLAD initialization failed" << std::endl;
        return false;
    }
    
    Renderer::initializeOpenGL();
    Renderer::initializePickingFramebuffer();
    
    return true;
}

void Application::initializeResources() {
    // Initialize global mesh cache
    MeshManager::initializeStaticMeshes(g_meshCache);
    
    // Print controls
    Renderer::printControls();
    
    // Load resources
    m_shader = new Shader("res/shaders/basic.shader");
    m_terrain = new Dem("res/dems/iceland_heightmap.png");
}

void Application::processFrame() {
    updateTiming();
    
    InputHandler::processInput(m_window);
    
    // Color picking pass (if enabled)
    if (g_appState.colorPickingMode) {
        Renderer::renderColorPickingPass(*m_shader, *m_terrain);
    }
    
    // Regular rendering
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Render left viewport (global view)
    Renderer::renderLeftViewport(*m_shader, *m_terrain);
    
    // Render right viewport (first-person view)
    Renderer::renderRightViewport(*m_shader, *m_terrain);

    // Handle Feature2D requests
    handleFeature2DRequests();

    glfwSwapBuffers(m_window);
    glfwPollEvents();
    
    // Update recording
    RecordingManager::updateRecording();
}

void Application::updateTiming() {
    float now = static_cast<float>(glfwGetTime());
    g_appState.deltaTime = now - g_appState.lastFrame;
    g_appState.lastFrame = now;
}

void Application::handleFeature2DRequests() {
    if (g_appState.feature2d.enabled) {
        if (g_appState.feature2d.requestIndexSnapshot) {
            Renderer::renderColorPickingPass(*m_shader, *m_terrain);  // needed for 3D mapping
            Feature2DManager::indexCurrentView(*m_shader, *m_terrain);
            g_appState.feature2d.requestIndexSnapshot = false;
        }
        if (g_appState.feature2d.requestMatchNow) {
            Renderer::renderColorPickingPass(*m_shader, *m_terrain);  // needed for 3D mapping
            Feature2DManager::matchAndSolve(*m_shader, *m_terrain);   // <-- this pushes the camera
            g_appState.feature2d.requestMatchNow = false;
        }
        if (g_appState.feature2d.requestGenerateDataset) {
            Feature2DManager::generateAutomaticDataset(*m_shader, *m_terrain);  // <-- generate automatic dataset
            g_appState.feature2d.requestGenerateDataset = false;
        }
    }
}

void Application::cleanup() {
    // Cleanup resources
    delete m_shader;
    delete m_terrain;
    
    // Cleanup static meshes
    MeshManager::cleanupStaticMeshes(g_meshCache);
    
    // Cleanup renderer
    Renderer::cleanup();
    
    // Terminate GLFW
    if (m_window) {
        glfwTerminate();
    }
}
