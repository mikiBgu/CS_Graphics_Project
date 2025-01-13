#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <Debugger.h>
#include <RubikCube.h>
#include <Shader.h>
#include <Texture.h>
#include <Camera.h>

#include <iostream>

/* Window size */
const unsigned int width = 800;
const unsigned int height = 800;
const float near = 0.1f;
const float far = 100.0f;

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
    window = glfwCreateWindow(width, height, "Rubik's Cube", NULL, NULL);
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

    /* Print OpenGL version */
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;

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

        /* Load texture */
        Texture texture("res/textures/plane.png");
        texture.Bind(0);

        /* Create camera and set perspective */
        Camera camera(width, height);
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)width / height, near, far);
        camera.EnableInputs(window);

        /* Set initial camera position (Move back to see the whole cube) */
        glm::vec3 cameraPosition = glm::vec3(0.0f, 0.0f, 8.0f); // Move camera further back
        glm::mat4 view = glm::lookAt(cameraPosition, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));

        /* Create Rubik's Cube */
        RubikCube rubikCube(3, "res/textures/plane.png");

        bool enableRotation = false;

        //float deltaTime = (float)1/60;
        // int time = 0;
        // int totalTime = 60;

        glm::mat4 rotationMatrix = glm::mat4(1.0f); // Persistent rotation matrix
        float rotationSpeed = 0.035f; // Speed of rotation

        while (!glfwWindowShouldClose(window))
        {
            /* Handle camera movement */
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            {
                cameraPosition.z += 0.1f; // Move forward
                view = glm::lookAt(cameraPosition, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            }
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            {
                cameraPosition.z -= 0.1f; // Move backward
                view = glm::lookAt(cameraPosition, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            }
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            {
                // Rotate left (negative Y axis)
                glm::mat4 incrementalRotation = glm::rotate(glm::mat4(1.0f), rotationSpeed, glm::vec3(0.0f, -1.0f, 0.0f));
                rotationMatrix = incrementalRotation * rotationMatrix;
            }
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            {
                // Rotate right (positive Y axis)
                glm::mat4 incrementalRotation = glm::rotate(glm::mat4(1.0f), rotationSpeed, glm::vec3(0.0f, 1.0f, 0.0f));
                rotationMatrix = incrementalRotation * rotationMatrix;
            }

            /* Set background color */
            GLCall(glClearColor(0.0f, 0.0f, 0.0f, 1.0f));
            GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

            /* Update transformations */
            glm::mat4 model = rotationMatrix;
            glm::mat4 mvp = proj * view * model;

            /* Update shader */
            shader.Bind();
            shader.SetUniformMat4f("u_MVP", mvp);
            shader.SetUniform1i("u_Texture", 0);

            /* Render the Rubik's Cube */
            rubikCube.Draw(shader);

            /* Swap buffers */
            glfwSwapBuffers(window);

            /* Poll events */
            glfwPollEvents();
        }
    }

    glfwTerminate();
    return 0;
}
