#include "RubikCube.h"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <chrono>
#include <thread>
#include <bitset>

RubikCube::RubikCube(int size, const std::string &texturePath, Shader &shader) : size(size), texturePath(texturePath), booleanLock(0)
{
    Initialize(shader);
}

void RubikCube::Initialize(Shader &shader)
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

                cubes.emplace_back(position, texturePath, shader);


            }
        }
    }
}

void RubikCube::Draw(Shader &shader, Camera &camera) const
{
    bool draw = true; //draw once first and only update when geometry changes - e.g. a rotation
    if (draw || currentRotation.has_value()) {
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
                cube.Draw(shader, camera);
            }
        }
        draw = false;
    }
}




void RubikCube::RotateFace(int axis, int layerIndex, float targetAngleDegrees, float speedDegreesPerFrame)
{
    if (currentRotation.has_value()) {
        return; // Prevent overlapping rotations
    }
    uint64_t bitMask = ((1 << size) - 1) << (axis * size);

    // Debug: Print bitMask in binary
    //std::cout << "bitMask (binary): " << std::bitset<64>(bitMask) << std::endl;

    if ((booleanLock & ~bitMask) != 0) // Another axis is preventing rotation
    {
        // Debug: Print booleanLock before returning
        //std::cout << "booleanLock (before check) (binary): " << std::bitset<64>(booleanLock) << std::endl;
        return;
    }

    if (targetAngleDegrees == 45.0f || targetAngleDegrees == -45.0f)
    {
        booleanLock ^= (1 << (axis * size + layerIndex)); // Lock/unlock current slot
        //std::cout << "booleanLock (after locking) (binary): " << std::bitset<64>(booleanLock) << std::endl;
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
                               
    


    for (int index : rotation.faceIndices)
    {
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



std::vector<int> RubikCube::GetFaceIndices(int axis, int layerIndex) {
    std::vector<int> indices;

    // Convert layerIndex (0,1,2) to actual cube position (-1,0,1)
    float mappedPosition = (layerIndex - 1.5f);
    const float EPSILON = 0.01f; // Small tolerance for floating-point precision

    for (size_t i = 0; i < cubes.size(); ++i) {
        // Extract world-space position from the model matrix
        glm::vec3 worldPos = glm::translate(cubes[i].GetModelMatrix(), glm::vec3(0.0f)) * glm::vec4(0, 0, 0, 1);

        // Check if the cube belongs to the specified layer along the given axis
        if ((axis == 0 && std::abs(worldPos.x - mappedPosition) <= EPSILON) ||
            (axis == 1 && std::abs(worldPos.y - mappedPosition) <= EPSILON) ||
            (axis == 2 && std::abs(worldPos.z - mappedPosition) <= EPSILON)) {
            indices.push_back(i);
        }
    }

    // Debugging output
    std::cout << "Axis " << axis << ", Layer " << layerIndex
              << " (Mapped to position " << mappedPosition << ") contains "
              << indices.size() << " cubes" << std::endl;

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
