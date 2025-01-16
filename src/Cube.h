#pragma once

#include <glm/glm.hpp>
#include "VertexArray.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "Shader.h"
#include "Texture.h"
#include <array>

// Add this at the top of Cube.h
enum class Face {
    FRONT,
    BACK,
    LEFT,
    RIGHT,
    TOP,
    BOTTOM
};

struct CubeColor {
    glm::vec3 front;  // Red
    glm::vec3 back;   // Orange
    glm::vec3 left;   // Green
    glm::vec3 right;  // Blue
    glm::vec3 top;    // White
    glm::vec3 bottom; // Yellow
};

class Cube
{
private:
    VertexBuffer vbo; // Stores the Vertex Buffer Object (VBO)
    VertexArray vao;  // Stores the Vertex Array Object (VAO)
    IndexBuffer ebo;  // Stores the Element Buffer Object (EBO)
    Texture texture;  // Texture applied to the cube

    glm::vec3 position;    // Cube's position in world space
    glm::vec3 rotation;    // Cube's rotation (x, y, z angles in degrees)
    glm::mat4 modelMatrix; // Transformation matrix
    std::array<int, 6> faceMapping;
    std::array<glm::vec3, 6> faceColors = {
        glm::vec3(1.0f, 0.0f, 0.0f),  // Front (Red)
        glm::vec3(0.0f, 1.0f, 0.0f),  // Back (Green)
        glm::vec3(0.0f, 0.0f, 1.0f),  // Left (Blue)
        glm::vec3(1.0f, 1.0f, 0.0f),  // Right (Yellow)
        glm::vec3(1.0f, 0.0f, 1.0f),  // Top (Magenta)
        glm::vec3(0.0f, 1.0f, 1.0f)   // Bottom (Cyan)
    };

    //void UpdateModelMatrix(); // Updates model matrix
    bool externalMatrixSet = false;
    

public:
    Cube(glm::vec3 position, const std::string &texturePath); // Constructor
    ~Cube();                                                  // Destructor

    void Draw(Shader &shader) const;          // Renders the cube
    void Rotate(glm::vec3 axis, float angle); // Rotates cube around an axis
    void RotateFace(Face face, float angle);
    glm::vec3 GetFaceNormal(Face face) const;
    glm::vec3 GetFaceCenter(Face face) const;
    bool IsOnFace(Face face, const glm::vec3& position) const;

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
    void clearRotation();
    //void addRotation(glm::vec3 axis, float angle);
    //glm::vec3 getRotationAngle();
    //void UpdateFaceMapping(const glm::vec3& axis, float angle);
    //void UpdateVertexColors();
};
