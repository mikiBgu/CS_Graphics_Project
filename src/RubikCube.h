#pragma once

#include <vector>
#include "Cube.h"
#include <optional>
#include <unordered_map>

class RubikCube
{
private:
    std::vector<Cube> cubes; // All the cubes that form the Rubik's Cube
    const int size;                // Size of the Rubik's Cube (e.g., 3 for 3x3x3)
    std::string texturePath; // Store texture path
    uint8_t halfRotation;
    uint64_t booleanLock;
    bool firstTime;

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
    // struct Vec3Hash {
    //     std::size_t operator()(const glm::vec3 &v) const {
    //         return std::hash<float>()(v.x) ^ std::hash<float>()(v.y) ^ std::hash<float>()(v.z);
    //     }
    // };
    //std::unordered_map<glm::vec3, std::array<glm::vec3, 6>, Vec3Hash> colorMap;

    void Initialize(); // Initializes the cube structure
    void LockUnlockFace(int axis, int layerIndex);

public:
    RubikCube(int size, const std::string &texturePath);

    void Draw(Shader &shader) const;                // Draws the entire Rubik's Cube
    //void RotateFace(int faceIndex, bool clockwise); // Rotates a specific face

    std::vector<int> GetFaceIndices(int axis, int layerIndex); // Returns indices of cubes in a given face
    glm::vec3 GetFaceAxis(int faceIndex) const;     // Returns the rotation axis for a face
    void RotateFace(int axis, int layerIndex, float targetAngleDegrees, float speedDegreesPerFrame);
    void UpdateRotation();
    bool IsRotating() const { return currentRotation.has_value(); }
    bool ValidateFace(const std::vector<int>& indices);
};
