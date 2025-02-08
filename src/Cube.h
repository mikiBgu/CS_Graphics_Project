#pragma once

#include <glm/glm.hpp>
#include "VertexArray.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "Shader.h"
#include "Texture.h"
#include <array>
#include "Camera.h"

class Cube
{
private:
    glm::vec3 position;    // Cube's position in world space
    glm::vec3 rotation;    // Cube's rotation (x, y, z angles in degrees)
    glm::mat4 modelMatrix; // Transformation matrix
    VertexBuffer vbo; // Stores the Vertex Buffer Object (VBO)
    IndexBuffer ebo;  // Stores the Element Buffer Object (EBO)
    Texture texture;  // Texture applied to the cube
    VertexArray vao;  // Stores the Vertex Array Object (VAO)
    //std::array<glm::vec3, 6> faceColors;
    std::vector<float> GenerateVertices(const glm::vec3& pos);
    glm::quat rotationQuat;
    

public:
    Cube(glm::vec3 position, const std::string &texturePath, Shader &shader); // Constructor
    ~Cube();                                                  // Destructor

    void Draw(Shader &shader, Camera &camera) const;          // Renders the cube
    void Rotate(glm::vec3 axis, float angle); // Rotates cube around an axis

    void UpdateModelMatrix(glm::vec3 axis);

    // Getter methods
    glm::vec3 GetPosition() const;
    void setPosition(glm::vec3 newPosition);
    glm::vec3 GetRotation() const;
    void setRotation(glm::vec3 newRotation);
    glm::mat4 GetModelMatrix() const;
    void SetModelMatrix(const glm::mat4& matrix) { 
        modelMatrix = matrix; 
    }
};
