#pragma once

#include <vector>
#include "Cube.h"

class RubikCube
{
private:
    std::vector<Cube> cubes; // All the cubes that form the Rubik's Cube
    int size;                // Size of the Rubik's Cube (e.g., 3 for 3x3x3)
    std::string texturePath; // Store texture path

    void Initialize(); // Initializes the cube structure

public:
    RubikCube(int size, const std::string &texturePath);

    void Draw(Shader &shader) const;                // Draws the entire Rubik's Cube
    void RotateFace(int faceIndex, bool clockwise); // Rotates a specific face

    std::vector<int> GetFaceIndices(int faceIndex); // Returns indices of cubes in a given face
    glm::vec3 GetFaceAxis(int faceIndex) const;     // Returns the rotation axis for a face
};
