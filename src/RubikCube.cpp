#include "RubikCube.h"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <chrono>
#include <thread>
#include <bitset>

RubikCube::RubikCube(int size, const std::string &texturePath) : size(size), texturePath(texturePath), booleanLock(0)
{
    Initialize();
}

void RubikCube::Initialize()
{
    cubes.clear();
    float spacing = 1.0f;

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
    bool draw = true; //draw once first and only update when geometry changes - e.g. a rotation
    if (draw || currentRotation.has_value()) {
        // for (const Cube &cube : cubes)
        // {
        //     cube.Draw(shader);
        // }
        for (const Cube &cube : cubes)
        {
            glm::vec3 pos = cube.GetPosition();

            int x = static_cast<int>(pos.x + size / 2.0f - 0.5f);
            int y = static_cast<int>(pos.y + size / 2.0f - 0.5f);
            int z = static_cast<int>(pos.z + size / 2.0f - 0.5f);

            // Check if the cube is on the outermost layer
            if (x == 0 || x == 1 || x == size - 2 || x == size - 1 ||
                y == 0 || y == 1 || y == size - 2 || y == size - 1 ||
                z == 0 || z == 1 || z == size - 2 || z == size - 1)
            {
                cube.Draw(shader);
            }
        }
        draw = false;
    }
}

void RubikCube::InitializeColors() {
    cubeColors.clear();
    cubeColors.resize(size * size * size);

    for (int x = 0; x < size; ++x) {
        for (int y = 0; y < size; ++y) {
            for (int z = 0; z < size; ++z) {
                int index = x + y * size + z * size * size;
                CubeletColors colors = {
                    CubeColor::NONE,  // Initialize all faces to NONE
                    CubeColor::NONE,
                    CubeColor::NONE,
                    CubeColor::NONE,
                    CubeColor::NONE,
                    CubeColor::NONE
                };

                // Assign colors only to outer faces
                if (x == size - 1) colors.right = CubeColor::RED;
                if (x == 0) colors.left = CubeColor::ORANGE;
                if (y == size - 1) colors.top = CubeColor::WHITE;
                if (y == 0) colors.bottom = CubeColor::YELLOW;
                if (z == size - 1) colors.front = CubeColor::GREEN;
                if (z == 0) colors.back = CubeColor::BLUE;

                cubeColors[index] = colors;
            }
        }
    }
}

glm::vec4 RubikCube::GetColorVector(CubeColor color) const {
    switch (color) {
        case CubeColor::WHITE: return glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
        case CubeColor::YELLOW: return glm::vec4(1.0f, 1.0f, 0.0f, 1.0f);
        case CubeColor::RED: return glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
        case CubeColor::ORANGE: return glm::vec4(1.0f, 0.5f, 0.0f, 1.0f);
        case CubeColor::GREEN: return glm::vec4(0.0f, 1.0f, 0.0f, 1.0f);
        case CubeColor::BLUE: return glm::vec4(0.0f, 0.0f, 1.0f, 1.0f);
        case CubeColor::NONE: return glm::vec4(0.2f, 0.2f, 0.2f, 1.0f);
    }
    return glm::vec4(0.0f);
}


void RubikCube::RotateFace(int axis, int layerIndex, float targetAngleDegrees, float speedDegreesPerFrame)
{
    if (currentRotation.has_value()) {
        return; // Prevent overlapping rotations
    }
    uint64_t bitMask = ((1 << size) - 1) << (axis * size);

    // Debug: Print bitMask in binary
    std::cout << "bitMask (binary): " << std::bitset<64>(bitMask) << std::endl;

    if ((booleanLock & ~bitMask) != 0) // Another axis is preventing rotation
    {
        // Debug: Print booleanLock before returning
        std::cout << "booleanLock (before check) (binary): " << std::bitset<64>(booleanLock) << std::endl;
        return;
    }

    if (targetAngleDegrees == 45.0f || targetAngleDegrees == -45.0f)
    {
        booleanLock ^= (1 << (axis * size + layerIndex)); // Lock/unlock current slot
        std::cout << "booleanLock (after locking) (binary): " << std::bitset<64>(booleanLock) << std::endl;
    }

    std::vector<int> faceIndices = GetFaceIndices(axis, layerIndex);
    glm::vec3 rotationAxis = GetFaceAxis(axis);

    // Initialize the rotation
    currentRotation = ActiveRotation{
        faceIndices,
        rotationAxis,
        0.0f,
        glm::radians(targetAngleDegrees),
        glm::radians(speedDegreesPerFrame)
    };
}


void RubikCube::UpdateRotation()
{
    if (!currentRotation.has_value()) {
        return;
    }

    auto& rotation = currentRotation.value();
    
    // Calculate this frame's rotation angle
    float remainingAngle = rotation.targetAngle - rotation.currentAngle;
    float frameRotation = glm::sign(remainingAngle) * 
                         glm::min(std::abs(remainingAngle), rotation.speed);
    glm::mat4 rotationMatrix = glm::rotate(glm::mat4(1.0f), frameRotation, rotation.axis); // Step 2: Rotate
                               
    


    for (int index : rotation.faceIndices)
    {
        // Rotate position
        glm::vec4 rotatedPos = rotationMatrix * glm::vec4(cubes[index].GetPosition(), 1.0f);
        glm::vec3 newPosition = glm::vec3(rotatedPos);
        cubes[index].setPosition(newPosition);
        
        // Rotate orientation
        cubes[index].Rotate(rotation.axis, glm::degrees(frameRotation));
    }


    // Update current angle
    rotation.currentAngle += frameRotation;

    // Check if rotation is complete
    if (std::abs(rotation.currentAngle - rotation.targetAngle) < 0.001f)
    {
        currentRotation.reset();
    }
}

std::vector<int> RubikCube::GetFaceIndices(int axis, int layerIndex)
{
    std::vector<int> indices;
    const float EPSILON = 0.05f; // Tolerance to account for floating-point errors

    float layerPosition = (layerIndex - (size - 1) / 2.0f); // Adjusted for center alignment

    for (size_t i = 0; i < cubes.size(); ++i)
    {
        const glm::vec3 &pos = cubes[i].GetPosition();
        glm::vec3 roundedPos = glm::round(pos * 100.0f) / 100.0f; // Reduce floating point errors

        switch (axis)
        {
        case 0: // X-axis layers
            if (std::abs(roundedPos.x - layerPosition) <= EPSILON)
                indices.push_back(i);
            break;
        case 1: // Y-axis layers
            if (std::abs(roundedPos.y - layerPosition) <= EPSILON)
                indices.push_back(i);
            break;
        case 2: // Z-axis layers
            if (std::abs(roundedPos.z - layerPosition) <= EPSILON)
                indices.push_back(i);
            break;
        }
    }

    // Debugging
    std::cout << "Axis " << axis << ", Layer " << layerIndex
              << " contains " << indices.size() << " cubes" << std::endl;

    return indices;
}


bool RubikCube::ValidateFace(const std::vector<int>& indices)
{
    if (indices.size() != size * size) {
        std::cout << "Warning: Invalid face size. Expected " << (size * size) 
                  << " but got " << indices.size() << std::endl;
        return false;
    }
    return true;
}

// ✅ Fixed GetFaceAxis (Ensures proper axis per face)
glm::vec3 RubikCube::GetFaceAxis(int axis) const
{
    switch (axis)
    {
    case 0: return glm::vec3(1, 0, 0); // X-axis
    case 1: return glm::vec3(0, 1, 0); // Y-axis
    case 2: return glm::vec3(0, 0, 1); // Z-axis
    default: return glm::vec3(0, 0, 0);
    }
}
