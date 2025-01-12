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

        /* Load texture (Restored from original main.cpp) */
        Texture texture("res/textures/plane.png");
        texture.Bind(0); // Ensure the texture is bound to slot 0

        /* Create camera */
        Camera camera(width, height);
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)width / height, near, far);
        camera.EnableInputs(window);

        /* Create Rubik's Cube */
        RubikCube rubikCube(3, "res/textures/plane.png"); // Pass texture path

        /* Main loop */
        while (!glfwWindowShouldClose(window))
        {
            /* Set background color */
            GLCall(glClearColor(0.0f, 0.0f, 0.0f, 1.0f));
            GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

            glm::mat4 rotation = glm::rotate(glm::mat4(1.0f),
                                             (float)glfwGetTime(),       // Rotates over time
                                             glm::vec3(1.0f, 1.0f, 0.0f) // Rotate on X and Y axes
            );

            /* Update transformations */
            glm::mat4 model = rotation;
            glm::mat4 view = camera.GetViewMatrix();
            glm::mat4 proj = camera.GetProjectionMatrix();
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
