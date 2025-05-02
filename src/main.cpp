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
#include <chrono>
#include <iostream>
#include <thread>

#define CUBE_SIZE 3

/* Window size */
const unsigned int width = 800;
const unsigned int height = 600;
const float FOVdegree = 45.0f;  // Field Of View Angle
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

        // /* Create camera and set perspective */
        // Camera camera(width, height);
        //glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)width / height, near, far);
        // camera.EnableInputs(window);

        // /* Set initial camera position (Move back to see the whole cube) */
        // glm::vec3 cameraPosition = glm::vec3(0.0f, 0.0f, 8.0f); // Move camera further back
        // glm::mat4 view = glm::lookAt(cameraPosition, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
                /* Create camera */
        Camera camera(width, height);
        camera.SetPerspective(FOVdegree, near, far);
        // camera.SetOrthographic(near, far);
        camera.TranslateProjection(glm::vec3(0.0f, 0.0f, -10.0f));
        glm::mat4 proj = camera.GetProjectionMatrix();
        glm::mat4 view = camera.GetViewMatrix();
        camera.EnableInputs(window);

        /* Create Rubik's Cube */
        RubikCube rubikCube(CUBE_SIZE, "res/textures/plane.png");

        glm::mat4 rotationMatrix = glm::mat4(1.0f); // Persistent rotation matrix
        const float cubeRotationSpeed = 0.035f; // Speed of rotation

        int clockWise = 1;

        const float faceRotationSpeed = 1.5f;
        float rotationAngle = 90.0f;
        bool canPressSpace = true;
        bool canPressZ = true;
        bool canPressA = true;

        float rotationAngleMouse = 0.0f;
        double prevTime = glfwGetTime();

        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        

        while (!glfwWindowShouldClose(window))
        {
            /* Simple timer */
            double crntTime = glfwGetTime();
            if (crntTime - prevTime >= 1 / 60)
            {
                rotationAngleMouse += 1.0f;
                prevTime = crntTime;
            }
            // /* Handle camera movement */
            // if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS){
            //     // if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            //     // {
            //     //     cameraPosition.z += 0.1f; // Move forward
            //     //     view = glm::lookAt(cameraPosition, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            //     // }
            //     // if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            //     // {
            //     //     cameraPosition.z -= 0.1f; // Move backward
            //     //     view = glm::lookAt(cameraPosition, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            //     // }
            //     if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            //     {
            //         // Rotate left (negative Y axis)
            //         glm::mat4 incrementalRotation = glm::rotate(glm::mat4(1.0f), cubeRotationSpeed, glm::vec3(0.0f, -1.0f, 0.0f));
            //         rotationMatrix *= incrementalRotation;
            //     }
            //     if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            //     {
            //         // Rotate right (positive Y axis)
            //         glm::mat4 incrementalRotation = glm::rotate(glm::mat4(1.0f), cubeRotationSpeed, glm::vec3(0.0f, 1.0f, 0.0f));
            //         rotationMatrix *= incrementalRotation;
            //     }
            // }
            // else {
            //     if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
            //     {
            //         if (canPressSpace)
            //         {
            //             clockWise *= -1;
            //             std::printf("Direction changed %d \n", clockWise);  
            //             canPressSpace = false; // Prevent further toggling until key is released
            //         }
            //     }
            //     else if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_RELEASE)
            //     {
            //         canPressSpace = true; // Allow toggling again when the key is released
            //     }
            //     // Key handling for rotations using the new RotateFace function
            //     if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS)
            //         rubikCube.RotateFace(1, CUBE_SIZE - 1, clockWise * rotationAngle, faceRotationSpeed);  // Top (highest Y-layer)

            //     if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            //         rubikCube.RotateFace(1, 0, clockWise * rotationAngle, faceRotationSpeed);  // Bottom (lowest Y-layer)

            //     if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS)
            //         rubikCube.RotateFace(0, 0, clockWise * rotationAngle, faceRotationSpeed);  // Left (lowest X-layer)

            //     if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
            //         rubikCube.RotateFace(0, CUBE_SIZE - 1, clockWise * rotationAngle, faceRotationSpeed);  // Right (highest X-layer)

            //     if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS)
            //         rubikCube.RotateFace(2, CUBE_SIZE - 1, clockWise * rotationAngle, faceRotationSpeed);  // Front (highest Z-layer)

            //     if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS)
            //         rubikCube.RotateFace(2, 0, clockWise * rotationAngle, faceRotationSpeed);  // Back (lowest Z-layer)

            //     if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS)
            //     {
            //         if (canPressZ && rotationAngle > 45.0f)
            //         {
            //             rotationAngle /= 2;
            //             std::printf("Rotation angle halved %f \n", rotationAngle);  
            //             canPressZ = false; // Prevent further toggling until key is released
            //         }
            //     }
            //     else if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_RELEASE)
            //     {
            //         canPressZ = true; // Allow toggling again when the key is released
            //     }
            //     if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            //     {
            //         if (canPressA && rotationAngle < 180.0f)
            //         {
            //             rotationAngle *= 2;
            //             std::printf("Rotation angle doubled %f \n", rotationAngle);  
            //             canPressA = false; // Prevent further toggling until key is released
            //         }
            //     }
            //     else if (glfwGetKey(window, GLFW_KEY_A) == GLFW_RELEASE)
            //     {
            //         canPressA = true; // Allow toggling again when the key is released
            //     }
            // }
            /* Set background color */
            GLCall(glClearColor(0.0f, 0.0f, 0.0f, 1.0f));
            GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

            proj = camera.GetProjectionMatrix();
            view = camera.GetViewMatrix();

            float currentFrame = glfwGetTime();
            camera.deltaTime = currentFrame - camera.lastFrame;
            camera.lastFrame = currentFrame;

            /* Update transformations */
            glm::mat4 model = rotationMatrix;
            glm::mat4 mvp = proj * view * model;

            /* Update shader */
            shader.Bind();
            shader.SetUniformMat4f("u_MVP", mvp);
            //shader.SetUniform1i("u_Texture", 0);


            /* Render the Rubik's Cube */
            rubikCube.UpdateRotation();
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
