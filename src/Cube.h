#pragma once

#include <glm/glm.hpp>
#include "VertexArray.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "Shader.h"
#include "Texture.h"

class Cube
{
private:
    VertexArray vao;  // Stores the Vertex Array Object (VAO)
    IndexBuffer ebo;  // Stores the Element Buffer Object (EBO)
    Texture texture;  // Texture applied to the cube

    glm::vec3 position;    // Cube's position in world space
    glm::vec3 rotation;    // Cube's rotation (x, y, z angles in degrees)
    glm::mat4 modelMatrix; // Transformation matrix
    VertexBuffer vbo; // Stores the Vertex Buffer Object (VBO)

    void UpdateModelMatrix(); // Updates model matrix

public:
    Cube(glm::vec3 position, const std::string &texturePath); // Constructor
    ~Cube();                                                  // Destructor

    void Draw(Shader &shader) const;          // Renders the cube
    void Rotate(glm::vec3 axis, float angle); // Rotates cube around an axis

    // Getter methods
    glm::vec3 GetPosition() const;
    glm::vec3 GetRotation() const;
    glm::mat4 GetModelMatrix() const;
};
