// CubeMixer.cpp
#include "CubeMixer.h"

void CubeMixer::MixCube(RubikCube &cube, int numMoves, GLFWwindow *window, Shader &shader, glm::mat4 proj, glm::mat4 view)
{
    // Initialize random seed.
    std::srand(std::time(nullptr));

    // Define rotation axes and layers.
    std::vector<int> axes = {0, 1, 2};   // X, Y, Z axes.
    std::vector<int> layers = {0, 1, 2}; // Example: 0 - top/front, 1 - middle, 2 - bottom/back.

    // Define rotation angles and speed.
    std::vector<float> angles = {90.0f, -90.0f}; // Clockwise and counterclockwise.
    float speed = 5.0f;                          // Example speed in degrees per frame.

    for (int i = 0; i < numMoves; i++)
    {
        // Select a random axis, layer, and angle.
        int axis = axes[std::rand() % axes.size()];
        int layerIndex = layers[std::rand() % layers.size()];
        float targetAngleDegrees = angles[std::rand() % angles.size()];

        // Perform the rotation.
        cube.RotateFace(axis, layerIndex, targetAngleDegrees, speed);

        // Print the move to the console.
        std::cout << "Move " << i + 1 << ": Rotate axis " << axis
                  << ", layer " << layerIndex
                  << ", by " << targetAngleDegrees
                  << " degrees, at speed " << speed << " degrees/frame" << std::endl;

        // Wait until the rotation is complete and render each step.
        while (cube.currentRotation.has_value())
        {
            // Clear the screen.
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            // Update shader uniforms.
            glm::mat4 mvp = proj * view;
            shader.Bind();
            shader.SetUniformMat4f("u_MVP", mvp);
            shader.SetUniform1i("u_Texture", 0);

            // Update and render the Rubik's Cube.
            cube.UpdateRotation();
            cube.Draw(shader);

            // Swap buffers and poll events.
            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }
}
