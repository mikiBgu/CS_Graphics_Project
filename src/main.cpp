#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <Debugger.h>
#include <Shader.h>
#include <Texture.h>
#include <Camera.h>
#include <Dem.h>

#include <iostream>
#include <chrono>
#include <thread>


/* Window size */
const unsigned int width = 800;
const unsigned int height = 600;
const float FOVdegree = 45.0f;  // Field Of View Angle
const float near = 0.1f;
const float far = 1000.0f;  // Increased for better terrain viewing

// Global flags for debugging
bool wireframeMode = false;
bool autoRotate = false;

// Function to handle keyboard input for debugging
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (key == GLFW_KEY_F1 && action == GLFW_PRESS)
        wireframeMode = !wireframeMode;  // Toggle wireframe mode
        
    if (key == GLFW_KEY_F2 && action == GLFW_PRESS)
        autoRotate = !autoRotate;  // Toggle auto-rotation
        
    // Escape key to exit application
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

int main(int argc, char *argv[])
{
    GLFWwindow *window;

    /* Initialize GLFW */
    if (!glfwInit())
    {
        return -1;
    }

    /* Set OpenGL to Version 3.3 */
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    /* Create a windowed mode window and its OpenGL context */
    window = glfwCreateWindow(width, height, "DEM Viewer", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    /* Make the window's context current */
    glfwMakeContextCurrent(window);

    /* Load GLAD */
    gladLoadGL();

    /* Set frame rate */
    glfwSwapInterval(1);  // V-Sync for smoother rendering

    /* Set key callback */
    glfwSetKeyCallback(window, key_callback);

    /* Print OpenGL version */
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  WASD: Move camera horizontally" << std::endl;
    std::cout << "  Space/Shift: Move camera up/down" << std::endl;
    std::cout << "  Mouse: Look around" << std::endl;
    std::cout << "  F1: Toggle wireframe mode" << std::endl;
    std::cout << "  F2: Toggle auto-rotation" << std::endl;
    std::cout << "  ESC: Exit application" << std::endl;

    /* Scope for automatic cleanup */
    {
        /* Enable transparency blending */
        GLCall(glEnable(GL_BLEND));
        GLCall(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));

        /* Enable depth buffer */
        GLCall(glEnable(GL_DEPTH_TEST));

        /* Load shader */
        Shader shader("res/shaders/basic.shader");
        shader.Bind();

        /* Create camera with improved settings */
        Camera camera(width, height);
        camera.SetPerspective(FOVdegree, near, far);
        
        // Adjust camera sensitivities for smoother movement
        camera.m_KeySensitivity = 5.0f;      // Base movement speed
        camera.m_MouseSensitivity = 0.1f;    // Mouse sensitivity
        camera.m_ScrollSensitivity = 2.0f;   // Scroll/zoom sensitivity
        
        // Position the camera at a good viewing point
        camera.TranslateProjection(glm::vec3(0.0f, 100.0f, 300.0f));
        
        // Enable camera input handling
        camera.EnableInputs(window);

        /* Create DEM */
        Dem dem("res/dems/iceland_heightmap.png");
        
        // Print terrain dimensions for debugging
        std::cout << "Terrain dimensions: " << dem.GetWidth() << " x " << dem.GetHeight() << std::endl;

        // Track rotation for auto-rotation
        float rotationAngle = 0.0f;
        double prevTime = glfwGetTime();

        // Disable cursor for FPS-style camera
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

        /* Main loop */
        while (!glfwWindowShouldClose(window))
        {
            /* Calculate delta time */
            float currentFrame = glfwGetTime();
            camera.deltaTime = currentFrame - camera.lastFrame;
            camera.lastFrame = currentFrame;

            /* Update rotation if auto-rotate is enabled */
            if (autoRotate) {
                rotationAngle += 10.0f * camera.deltaTime;  // Smooth rotation based on delta time
            }

            /* Process keyboard input for smooth camera movement */
            camera.ProcessKeyboardInput(window);

            /* Set background color */
            GLCall(glClearColor(0.1f, 0.1f, 0.1f, 1.0f));
            GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
            
            /* Get updated matrices */
            glm::mat4 view = camera.GetViewMatrix();
            glm::mat4 proj = camera.GetProjectionMatrix();

            /* Create model matrix for potential rotation */
            glm::mat4 model = glm::mat4(1.0f);
            
            if (autoRotate) {
                model = glm::rotate(model, glm::radians(rotationAngle), glm::vec3(0.0f, 1.0f, 0.0f));
            }
            
            /* Create MVP matrix */
            glm::mat4 mvp = proj * view * model;

            /* Update shader */
            shader.Bind();
            shader.SetUniformMat4f("u_MVP", mvp);

            /* Set wireframe mode if toggled */
            dem.SetWireframeMode(wireframeMode);
            
            /* Draw the DEM */
            dem.Draw(shader);

            /* Swap buffers */
            glfwSwapBuffers(window);

            /* Poll events */
            glfwPollEvents();
        }
    }

    glfwTerminate();
    return 0;
}