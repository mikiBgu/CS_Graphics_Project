#pragma once

#include <glm/glm.hpp>
#include <Shader.h>

class Cube
{
private:
    glm::vec3 position;    // Position of the cube
    glm::vec3 rotation;    // Current rotation of the cube
    glm::mat4 modelMatrix; // Transformation matrix for the cube
    int id;                // Unique ID for color picking

public:
    Cube(glm::vec3 position, int id);

    void Draw(Shader &shader) const;          // Render the cube
    void Rotate(glm::vec3 axis, float angle); // Rotate the cube around an axis
    void UpdateModelMatrix();                 // Update the cube's transformation matrix

    glm::vec3 GetPosition() const;
    glm::vec3 GetRotation() const;
    glm::mat4 GetModelMatrix() const;
    int GetID() const;
};