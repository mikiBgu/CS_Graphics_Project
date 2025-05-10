// #include <glad/glad.h>
// #include <GLFW/glfw3.h>
// #include <glm/glm.hpp>
// #include <glm/gtc/matrix_transform.hpp>

// #include <Debugger.h>
// #include <RubikCube.h>
// #include <Shader.h>
// #include <Texture.h>
// #include <Camera.h>
// #include <Dem.h>

// #include <iostream>
// #include <chrono>
// #include <iostream>
// #include <thread>

// #define CUBE_SIZE 3

// /* Window size */
// const unsigned int width = 800;
// const unsigned int height = 600;
// const float FOVdegree = 45.0f;  // Field Of View Angle
// const float near = 0.1f;
// const float far = 100.0f;

// int main(int argc, char *argv[])
// {
//     GLFWwindow *window;

//     /* Initialize GLFW */
//     if (!glfwInit())
//     {
//         return -1;
//     }

//     /* Set OpenGL to Version 3.3 */
//     glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
//     glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
//     glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

//     /* Create a windowed mode window and its OpenGL context */
//     window = glfwCreateWindow(width, height, "Dem", NULL, NULL);
//     if (!window)
//     {
//         glfwTerminate();
//         return -1;
//     }

//     /* Make the window's context current */
//     glfwMakeContextCurrent(window);

//     /* Load GLAD */
//     gladLoadGL();

//     /* Set frame rate */
//     glfwSwapInterval(1);

//     /* Print OpenGL version */
//     std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;

//     /* Scope for automatic cleanup */
//     {
//         /* Enable transparency blending */
//         GLCall(glEnable(GL_BLEND));
//         GLCall(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));

//         /* Enable depth buffer */
//         GLCall(glEnable(GL_DEPTH_TEST));

//         /* Load shader */
//         Shader shader("res/shaders/basic.shader");
//         shader.Bind();

//         /* Load texture */
//         // Texture texture("res/textures/plane.png");
//         // texture.Bind(0);

//         // /* Create camera and set perspective */
//                 /* Create camera */
//         Camera camera(width, height);
//         camera.SetPerspective(FOVdegree, near, far);
//         // camera.SetOrthographic(near, far);
//         camera.TranslateProjection(glm::vec3(0.0f, 0.0f, -10.0f));
//         glm::mat4 proj = camera.GetProjectionMatrix();
//         glm::mat4 view = camera.GetViewMatrix();
//         camera.EnableInputs(window);

//         /* Create Rubik's Cube */
//         //RubikCube rubikCube(CUBE_SIZE, "res/textures/plane.png");

//         Dem dem("res/dems/iceland_heightmap.png");

//         // glm::mat4 rotationMatrix = glm::mat4(1.0f); // Persistent rotation matrix

//         float rotationAngleMouse = 0.0f;
//         double prevTime = glfwGetTime();

//         glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        

//         while (!glfwWindowShouldClose(window))
//         {
//             /* Simple timer */
//             double crntTime = glfwGetTime();
//             if (crntTime - prevTime >= 1 / 60)
//             {
//                 rotationAngleMouse += 1.0f;
//                 prevTime = crntTime;
//             }
//             // /* Handle camera movement */

//             /* Set background color */
//             GLCall(glClearColor(0.1f, 0.1f, 0.1f, 1.0f));
//             GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
            
//             camera.TranslateProjection(glm::vec3(0.0f, 300.0f, 300.0f));

//             proj = camera.GetProjectionMatrix();
//             view = camera.GetViewMatrix();

//             float currentFrame = glfwGetTime();
//             camera.deltaTime = currentFrame - camera.lastFrame;
//             camera.lastFrame = currentFrame;

//             // /* Update transformations */
//             // glm::mat4 model = rotationMatrix;
//             //glm::mat4 mvp = proj * view;

//             // glm::mat4 model = glm::mat4(1.0f);
//             // model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0, 0.0, 0.0)); // lay it flat

//             glm::mat4 mvp = proj * view;
//             //shader.SetUniformMat4f("u_MVP", mvp);
//             //shader.SetUniformMat4f("u_MVP", mvp);

//             /* Update shader */
//             shader.Bind();
//             shader.SetUniformMat4f("u_MVP", mvp);
//             shader.Unbind();

            
//             //shader.SetUniform1i("u_Texture", 0);


//             // /* Render the Rubik's Cube */
//             // rubikCube.UpdateRotation();
//             // rubikCube.Draw(shader);

//             dem.Draw(shader);

//             /* Swap buffers */
//             glfwSwapBuffers(window);

//             /* Poll events */
//             glfwPollEvents();
//         }
//     }

//     glfwTerminate();
//     return 0;
// }


#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <Debugger.h>
#include <RubikCube.h>
#include <Shader.h>
#include <Texture.h>
#include <Camera.h>
#include <Dem.h>

#include <iostream>
#include <chrono>
#include <thread>

#define CUBE_SIZE 3

/* Window size */
const unsigned int width = 800;
const unsigned int height = 600;
const float FOVdegree = 45.0f;  // Field Of View Angle
const float near = 0.1f;
const float far = 1000.0f;  // Increased to see more distant terrain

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
    glfwSwapInterval(1);

    /* Set key callback */
    glfwSetKeyCallback(window, key_callback);

    /* Print OpenGL version */
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  F1: Toggle wireframe mode" << std::endl;
    std::cout << "  F2: Toggle auto-rotation" << std::endl;
    std::cout << "  WASD: Move camera" << std::endl;
    std::cout << "  Mouse: Look around" << std::endl;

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

        /* Create camera */
        Camera camera(width, height);
        camera.SetPerspective(FOVdegree, near, far);
        
        // Position the camera to view the terrain from a good angle
        // These values may need adjustment based on your DEM size
        camera.TranslateProjection(glm::vec3(0.0f, 100.0f, 300.0f));
        glm::mat4 proj = camera.GetProjectionMatrix();
        glm::mat4 view = camera.GetViewMatrix();
        camera.EnableInputs(window);

        /* Create DEM */
        Dem dem("res/dems/iceland_heightmap.png");
        
        // Print terrain dimensions for debugging
        std::cout << "Terrain dimensions: " << dem.GetWidth() << " x " << dem.GetHeight() << std::endl;

        float rotationAngle = 0.0f;
        double prevTime = glfwGetTime();

        // Use normal cursor mode for debugging (comment this out to go back to disabled)
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

        while (!glfwWindowShouldClose(window))
        {
            /* Simple timer */
            double crntTime = glfwGetTime();
            if (crntTime - prevTime >= 1 / 60)
            {
                rotationAngle += 0.5f;  // Slower rotation
                prevTime = crntTime;
            }

            /* Handle camera movement */
            float currentFrame = glfwGetTime();
            camera.deltaTime = currentFrame - camera.lastFrame;
            camera.lastFrame = currentFrame;

            /* Set background color */
            GLCall(glClearColor(0.1f, 0.1f, 0.1f, 1.0f));
            GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
            
            /* Update view matrix based on camera inputs */
            view = camera.GetViewMatrix();
            proj = camera.GetProjectionMatrix();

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