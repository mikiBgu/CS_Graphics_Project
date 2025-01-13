#include "RubikCube.h"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <chrono>
#include <thread>

RubikCube::RubikCube(int size, const std::string &texturePath) : size(size), texturePath(texturePath)
{
    Initialize();
}

void RubikCube::Initialize()
{
    cubes.clear();
    float spacing = 1.12f;

    for (int x = 0; x < size; ++x)
    {
        for (int y = 0; y < size; ++y)
        {
            for (int z = 0; z < size; ++z)
            {
                glm::vec3 position = glm::vec3(
                    (x - size / 2.0f + 0.5f) * spacing,
                    (y - size / 2.0f + 0.5f) * spacing,
                    (z - size / 2.0f + 0.5f) * spacing);

                std::cout << "Creating Cube at: " << position.x << ", " << position.y << ", " << position.z << std::endl;

                cubes.emplace_back(position, texturePath);
            }
        }
    }
}

void RubikCube::Draw(Shader &shader) const
{
    for (const Cube &cube : cubes)
    {
        cube.Draw(shader);
    }
}

// ✅ Updated RotateFace with Smooth Rotation
void RubikCube::RotateFace(int faceIndex, bool clockwise)
{
    std::vector<int> faceIndices = GetFaceIndices(faceIndex);
    glm::vec3 rotationAxis = GetFaceAxis(faceIndex);
    float targetAngle = (clockwise) ? glm::radians(90.0f) : glm::radians(-90.0f);

    std::cout << "Rotating face " << faceIndex << (clockwise ? " clockwise" : " counterclockwise") << std::endl;

    float currentAngle = 0.0f;
    float step = glm::radians(5.0f); // Rotate 5 degrees per frame

    while (currentAngle < glm::abs(targetAngle))
    {
        for (int index : faceIndices)
        {
            cubes[index].Rotate(rotationAxis, step);
        }

        currentAngle += step;
        std::this_thread::sleep_for(std::chrono::milliseconds(10)); // Slow down animation
    }

    // Update Cube positions logically (TODO: Implement logic for reordering cubes in data structure)
}

// ✅ Fixed GetFaceIndices (Properly selects cubes per face)
std::vector<int> RubikCube::GetFaceIndices(int faceIndex)
{
    std::vector<int> indices;
    for (int i = 0; i < cubes.size(); ++i)
    {
        const glm::vec3 &pos = cubes[i].GetPosition();
        switch (faceIndex)
        {
        case 0: // Top face
            if (pos.y >= size / 2.0f - 1.0f)
                indices.push_back(i);
            break;
        case 1: // Bottom face
            if (pos.y <= -size / 2.0f + 1.0f)
                indices.push_back(i);
            break;
        case 2: // Left face
            if (pos.x <= -size / 2.0f + 1.0f)
                indices.push_back(i);
            break;
        case 3: // Right face
            if (pos.x >= size / 2.0f - 1.0f)
                indices.push_back(i);
            break;
        case 4: // Front face
            if (pos.z >= size / 2.0f - 1.0f)
                indices.push_back(i);
            break;
        case 5: // Back face
            if (pos.z <= -size / 2.0f + 1.0f)
                indices.push_back(i);
            break;
        }
    }
    return indices;
}

// ✅ Fixed GetFaceAxis (Ensures proper axis per face)
glm::vec3 RubikCube::GetFaceAxis(int faceIndex) const
{
    switch (faceIndex)
    {
    case 0:
    case 1:
        return glm::vec3(0, 1, 0); // Y-axis for top/bottom
    case 2:
    case 3:
        return glm::vec3(1, 0, 0); // X-axis for left/right
    case 4:
    case 5:
        return glm::vec3(0, 0, 1); // Z-axis for front/back
    default:
        return glm::vec3(0, 0, 0);
    }
}
