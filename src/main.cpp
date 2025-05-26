#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <stb/stb_image_write.h>

#include <Debugger.h>
#include <Shader.h>
#include <Texture.h>
#include <Camera.h>
#include <Dem.h>

#include <iostream>
#include <chrono>
#include <thread>

/* Window size */
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// Global variables
int useWireframe = 0;
int displayGrayscale = 0;

bool globalCamera = false;
bool canChangeCamera = true;

// Camera setup - match tutorial camera settings
Camera camera_view(glm::vec3(67.0f, 627.5f, 169.9f),
              glm::vec3(0.0f, 1.0f, 0.0f),
              -128.1f, -42.4f);
Camera camera_global(glm::vec3(67.0f, 627.5f, 169.9f),
              glm::vec3(0.0f, 1.0f, 0.0f),
              -128.1f, -42.4f);
              
// Camera camera = camera_view;
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// Timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

unsigned int screenshotNumber = 0;

int screenShotCounter = 1;

// Callback functions - matching tutorial approach
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int modifiers);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);

void SaveScreenshot(const std::string& filename, int width, int height);

int main()
{
    // Initialize GLFW
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    // Set OpenGL version and profile
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // Create GLFW window
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "DEM Terrain Renderer", NULL, NULL);
    if (!window)
    {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    
    // Set callbacks - matching tutorial approach
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // Capture mouse for camera control
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Setup primitives
    //glPatchParameteri(GL_PATCH_VERTICES, 4);

    // Load GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // Configure OpenGL
    glEnable(GL_DEPTH_TEST);

    
    
    // Print controls
    std::cout << "Controls:" << std::endl;
    std::cout << "  W/A/S/D: Move camera" << std::endl;
    std::cout << "  Mouse: Look around" << std::endl;
    std::cout << "  Space: Toggle wireframe mode" << std::endl;
    std::cout << "  G: Toggle grayscale mode" << std::endl;
    std::cout << "  ESC: Exit" << std::endl;

    // Load shader - adjust to match your shader setup
    Shader shader("res/shaders/basic.shader");
    
    // Load DEM heightmap
    Dem terrain("res/dems/iceland_heightmap.png");

    // Main rendering loop
    while (!glfwWindowShouldClose(window))
    {
        // Calculate delta time
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Process input
        processInput(window);

        // Clear buffers
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Prepare shader
        shader.Bind();

        Camera currentCamera = globalCamera ? camera_global : camera_view;
        
        // Set up view/projection transformations
        glm::mat4 projection = glm::perspective(glm::radians(currentCamera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100000.0f);
        glm::mat4 view = currentCamera.GetViewMatrix();
        // shader.SetUniformMat4f("projection", projection);
        // shader.SetUniformMat4f("view", view);
        
        // Set model matrix
        //glm::mat4 model = glm::mat4(1.0f);
        shader.SetUniformMat4f("u_MVP", projection * view);
        
        // Update wireframe status from global variable
        terrain.SetWireframeMode(useWireframe != 0);
        
        // Draw terrain
        terrain.Draw(shader);

        // Swap buffers and poll events
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Terminate GLFW
    glfwTerminate();
    return 0;
}

// Process input function - matching tutorial approach
void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS && canChangeCamera)
    {
        globalCamera = !globalCamera;
        canChangeCamera = false;
    }
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_RELEASE)
    {
        canChangeCamera = true;
    }
    // Camera movement controls
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera_view.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera_view.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera_view.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera_view.ProcessKeyboard(RIGHT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS)
        SaveScreenshot("../bin/res/screenShots/", 800, 600);
    
}

// Framebuffer size callback - matching tutorial approach
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// Key callback - matching tutorial approach
void key_callback(GLFWwindow* window, int key, int scancode, int action, int modifiers)
{
    if (action == GLFW_PRESS)
    {
        switch (key)
        {
            case GLFW_KEY_SPACE:
                useWireframe = 1 - useWireframe;
                break;
            case GLFW_KEY_G:
                displayGrayscale = 1 - displayGrayscale;
                break;
            default:
                break;
        }
    }
}

// Mouse callback - matching tutorial approach
void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // Reversed since y-coordinates go from bottom to top

    lastX = xpos;
    lastY = ypos;

    camera_view.ProcessMouseMovement(xoffset, yoffset);
}

// Scroll callback - matching tutorial approach
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera_view.ProcessMouseScroll(yoffset);
}

void SaveScreenshot(const std::string& filename, int width, int height)
{
    // Allocate buffer to hold RGBA pixels
    unsigned char* pixels = new unsigned char[width * height * 3];

    // Read pixels from the framebuffer
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK); // or GL_BACK if you're double-buffering
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels);

    // Flip image vertically (OpenGL's origin is bottom-left, images use top-left)
    for (int j = 0; j < height / 2; ++j)
    {
        for (int i = 0; i < width * 3; ++i)
        {
            std::swap(pixels[j * width * 3 + i], pixels[(height - 1 - j) * width * 3 + i]);
        }
    }

    // Create dynamic filename
    std::ostringstream filenameStream;
    filenameStream << filename << screenShotCounter << ".png";
    std::string fullFilename = filenameStream.str();

    // Write image as PNG
    if (!stbi_write_png(fullFilename.c_str(), width, height, 3, pixels, width * 3))
    {
        std::cout << "failed to save screenshot to: " << fullFilename.c_str() << "\n";;
    }
    else
    {
        std::cout << "Saving screenshot to: " << fullFilename.c_str() << "\n";
        screenShotCounter++;
    }

    delete[] pixels;
}
