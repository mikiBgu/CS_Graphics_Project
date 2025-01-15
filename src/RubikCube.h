#pragma once

#include <vector>
#include "Cube.h"
#include <optional>

class RubikCube
{
private:
    std::vector<Cube> cubes; // All the cubes that form the Rubik's Cube
    const int size;                // Size of the Rubik's Cube (e.g., 3 for 3x3x3)
    std::string texturePath; // Store texture path
    uint8_t halfRotation;

    struct CubeState {
        glm::vec3 position;
        glm::vec3 orientation;  // Euler angles
    };

    struct ActiveRotation {
        std::vector<int> faceIndices;
        glm::vec3 axis;
        glm::vec3 pivot;
        float currentAngle;
        float targetAngle;
        float speed;
        std::vector<CubeState> initialStates;  // Store initial states of rotating cubes
    };

    std::optional<ActiveRotation> currentRotation;

    void Initialize(); // Initializes the cube structure

public:
    RubikCube(int size, const std::string &texturePath);

    void Draw(Shader &shader) const;                // Draws the entire Rubik's Cube
    //void RotateFace(int faceIndex, bool clockwise); // Rotates a specific face

    std::vector<int> GetFaceIndices(int faceIndex); // Returns indices of cubes in a given face
    glm::vec3 GetFaceAxis(int faceIndex) const;     // Returns the rotation axis for a face
    void RotateFace(int faceIndex, float targetAngleDegrees, float speedDegreesPerFrame, glm::vec3 axis);
    void UpdateRotation();
    bool IsRotating() const { return currentRotation.has_value(); }
    bool ValidateFace(const std::vector<int>& indices);
};
