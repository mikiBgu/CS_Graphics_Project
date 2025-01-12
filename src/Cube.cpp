#include "Cube.h"
#include <glm/gtc/matrix_transform.hpp> // Include this header for glm::rotate

Cube::Cube(glm::vec3 position, int id)
    : position(position), rotation(0.0f), modelMatrix(1.0f), id(id)
{
    UpdateModelMatrix();
}

void Cube::Draw(Shader &shader) const
{
    // Bind shader and set uniforms if necessary
    shader.Bind();
    shader.SetUniformMat4f("u_ModelMatrix", modelMatrix);
    // Draw cube (actual draw call would be implemented in rendering logic)
}

void Cube::Rotate(glm::vec3 axis, float angle)
{
    // Apply rotation transformation
    rotation += axis * angle;
    modelMatrix = glm::rotate(modelMatrix, glm::radians(angle), axis);
}

void Cube::UpdateModelMatrix()
{
    // Update the model matrix using position and rotation
    modelMatrix = glm::translate(glm::mat4(1.0f), position);
    modelMatrix = glm::rotate(modelMatrix, glm::radians(rotation.x), glm::vec3(1, 0, 0));
    modelMatrix = glm::rotate(modelMatrix, glm::radians(rotation.y), glm::vec3(0, 1, 0));
    modelMatrix = glm::rotate(modelMatrix, glm::radians(rotation.z), glm::vec3(0, 0, 1));
}

glm::vec3 Cube::GetPosition() const
{
    return position;
}

glm::vec3 Cube::GetRotation() const
{
    return rotation;
}

glm::mat4 Cube::GetModelMatrix() const
{
    return modelMatrix;
}

int Cube::GetID() const
{
    return id;
}
