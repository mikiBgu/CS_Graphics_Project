#pragma once

#include <vector>
#include <Cube.h>
#include <Shader.h>

class RubikCube
{
private:
    std::vector<Cube> cubes; // All cubes in the Rubik's cube
    int size;                // Size of the Rubik's cube (e.g., 3 for 3x3x3)
    bool rotationLocked[6];  // Lock state for face rotations

public:
    RubikCube(int size = 3);

    void Initialize();                              // Create the Rubik's cube structure
    void Draw(Shader &shader) const;                // Render all cubes
    void RotateFace(int faceIndex, bool clockwise); // Rotate a specific face
    void Update();                                  // Update cube state

    std::vector<int> GetFaceIndices(int faceIndex); // Get the indices of cubes on a face
    bool IsRotationAllowed(int faceIndex) const;    // Check if a rotation is valid

    void SelectCube(int id);                    // Select a cube using color picking
    void MoveSelectedCube(glm::vec3 direction); // Move selected cube
};
