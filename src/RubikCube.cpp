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
        for (const Cube &cube : cubes)
        {
            cube.Draw(shader);
            draw = false;
        }
    }
}

void RubikCube::RotateFace(int faceIndex, float targetAngleDegrees, float speedDegreesPerFrame, glm::vec3 axis)
{
    if (currentRotation.has_value()) {
        return; // Prevent overlapping rotations
    }

    std::vector<int> faceIndices = GetFaceIndices(faceIndex);
    //glm::vec3 rotationAxis = GetFaceAxis(faceIndex);
    
    // Calculate pivot point
    glm::vec3 pivot(0.0f);
    for (int index : faceIndices) {
        pivot += cubes[index].GetPosition();
    }
    pivot /= static_cast<float>(faceIndices.size());

    // Initialize the rotation
    currentRotation = ActiveRotation{
        faceIndices,
        axis,
        pivot,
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
    
    // Create rotation matrix for this frame
    glm::mat4 rotationMatrix = glm::translate(glm::mat4(1.0f), rotation.pivot) * // Step 1: Translate to pivot
                               glm::rotate(glm::mat4(1.0f), frameRotation, rotation.axis) * // Step 2: Rotate
                               glm::translate(glm::mat4(1.0f), -rotation.pivot); // Step 3: Translate back

    // Apply rotation to all cubes in the face
    for (int index : rotation.faceIndices)
    {
        // Rotate position
        glm::vec4 rotatedPos = rotationMatrix * glm::vec4(cubes[index].GetPosition(), 1.0f);
        cubes[index].setPosition(glm::vec3(rotatedPos));
        
        // Rotate orientation
        cubes[index].Rotate(rotation.axis, glm::degrees(frameRotation));
    }

    // Update current angle
    rotation.currentAngle += frameRotation;

    // Check if rotation is complete
    if (std::abs(rotation.currentAngle - rotation.targetAngle) < 0.001f)
    {
        for (int index : rotation.faceIndices)
        {
            cubes[index].addRotation(rotation.axis, rotation.targetAngle);
            if ((int)cubes[index].getRotationAngle().x % 90 == 0 || (int)cubes[index].getRotationAngle().y % 90 == 0 || (int)cubes[index].getRotationAngle().z % 90 == 0)
            {
                cubes[index].clearRotation();
            }
        }
        // Clear the current rotation
        currentRotation.reset();
    }
}

std::vector<int> RubikCube::GetFaceIndices(int faceIndex)
{
    std::vector<int> indices;
    const float EPSILON = 0.05f; // Slightly larger tolerance to account for floating-point errors
    
    float layerPosition = (size - 1) * 0.5f;
    
    for (size_t i = 0; i < cubes.size(); ++i)
    {
        const glm::vec3 &pos = cubes[i].GetPosition();
        
        // Round positions to handle floating point errors
        glm::vec3 roundedPos = glm::round(pos * 100.0f) / 100.0f;
        
        switch (faceIndex)
        {
        case 0: // Top face (Y+)
            if (std::abs(roundedPos.y - layerPosition) <= EPSILON)
                indices.push_back(i);
            break;
        case 1: // Bottom face (Y-)
            if (std::abs(roundedPos.y + layerPosition) <= EPSILON)
                indices.push_back(i);
            break;
        case 2: // Left face (X-)
            if (std::abs(roundedPos.x + layerPosition) <= EPSILON)
                indices.push_back(i);
            break;
        case 3: // Right face (X+)
            if (std::abs(roundedPos.x - layerPosition) <= EPSILON)
                indices.push_back(i);
            break;
        case 4: // Front face (Z+)
            if (std::abs(roundedPos.z - layerPosition) <= EPSILON)
                indices.push_back(i);
            break;
        case 5: // Back face (Z-)
            if (std::abs(roundedPos.z + layerPosition) <= EPSILON)
                indices.push_back(i);
            break;
        }
    }
    
    // Debug print
    std::cout << "Face " << faceIndex << " contains " << indices.size() 
              << " cubes (should be " << size * size << ")" << std::endl;
              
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
glm::vec3 RubikCube::GetFaceAxis(int faceIndex) const
{
    switch (faceIndex)
    {
    case 0:
        return glm::vec3(0, 1, 0);
    case 1:
        return glm::vec3(0, 1, 0); // Y-axis for top/bottom
    case 2:
        return glm::vec3(1, 0, 0);
    case 3:
        return glm::vec3(1, 0, 0); // X-axis for left/right
    case 4:
        return glm::vec3(0, 0, 1);
    case 5:
        return glm::vec3(0, 0, 1); // Z-axis for front/back
    default:
        return glm::vec3(0, 0, 0);
    }
}
