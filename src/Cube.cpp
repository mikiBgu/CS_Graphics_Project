#include "Cube.h"
#include "VertexBufferLayout.h"
#include <glm/gtc/matrix_transform.hpp>

// Cube vertex data (positions, colors, texture coordinates)
static const float vertices[] = {
    // Positions          // Colors          // Texture Coords
    // Front face
    -0.5f, -0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.5f, -0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,
    0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f,
    -0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f,

    // Back face
    -0.5f, -0.5f, -0.5f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f,
    0.5f, -0.5f, -0.5f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f,
    0.5f, 0.5f, -0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    -0.5f, 0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,

    // Left face
    -0.5f, -0.5f, -0.5f, 0.0f, 1.0f, 0.5f, 0.0f, 0.0f,
    -0.5f, -0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 1.0f, 0.0f,
    -0.5f, 0.5f, 0.5f, 1.0f, 0.5f, 0.5f, 1.0f, 1.0f,
    -0.5f, 0.5f, -0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 1.0f,

    // Right face
    0.5f, -0.5f, -0.5f, 1.0f, 0.5f, 0.0f, 0.0f, 0.0f,
    0.5f, -0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 1.0f, 0.0f,
    0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 0.5f, 1.0f, 1.0f,
    0.5f, 0.5f, -0.5f, 0.5f, 1.0f, 0.5f, 0.0f, 1.0f,

    // Top face
    -0.5f, 0.5f, -0.5f, 1.0f, 1.0f, 0.5f, 0.0f, 0.0f,
    0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 0.0f,
    0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 0.5f, 1.0f, 1.0f,
    -0.5f, 0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 1.0f,

    // Bottom face
    -0.5f, -0.5f, -0.5f, 1.0f, 0.0f, 0.5f, 0.0f, 0.0f,
    0.5f, -0.5f, -0.5f, 0.5f, 1.0f, 0.5f, 1.0f, 0.0f,
    0.5f, -0.5f, 0.5f, 0.0f, 0.5f, 1.0f, 1.0f, 1.0f,
    -0.5f, -0.5f, 0.5f, 1.0f, 0.5f, 0.5f, 0.0f, 1.0f};

// Cube indices (for EBO)
static const unsigned int indices[] = {
    0, 1, 2, 2, 3, 0,       // Front face
    4, 5, 6, 6, 7, 4,       // Back face
    8, 9, 10, 10, 11, 8,    // Left face
    12, 13, 14, 14, 15, 12, // Right face
    16, 17, 18, 18, 19, 16, // Top face
    20, 21, 22, 22, 23, 20  // Bottom face
};

// Constructor
Cube::Cube(glm::vec3 position, const std::string &texturePath)
    : position(position), rotation(0.0f), modelMatrix(1.0f),
      vbo(vertices, sizeof(vertices)), ebo(indices, sizeof(indices)), texture(texturePath)
{
    faceMapping = {0, 1, 2, 3, 4, 5};
    totalRotation = glm::vec3(0.0f);

    vao.Bind();
    vbo.Bind();
    ebo.Bind();

    // ✅ FIX: Use `VertexBufferLayout` instead of `AddAttribute`
    VertexBufferLayout layout;
    layout.Push<float>(3); // Position (x, y, z)
    layout.Push<float>(3); // Color (r, g, b)
    layout.Push<float>(2); // Texture coordinates (u, v)

    vao.AddBuffer(vbo, layout); // Correct way to set up attributes

    vao.Unbind();
    vbo.Unbind();
    ebo.Unbind();

    UpdateModelMatrix();
}

// Destructor
Cube::~Cube() {}

// Updates the model transformation matrix
void Cube::UpdateModelMatrix()
{
    // Reset the model matrix to the identity matrix
    modelMatrix = glm::mat4(1.0f);

    // Apply translation to the position
    modelMatrix = glm::translate(modelMatrix, position);

    // Apply rotation around the local axes
    modelMatrix = glm::rotate(modelMatrix, glm::radians(rotation.x), glm::vec3(1, 0, 0));
    modelMatrix = glm::rotate(modelMatrix, glm::radians(rotation.y), glm::vec3(0, 1, 0));
    modelMatrix = glm::rotate(modelMatrix, glm::radians(rotation.z), glm::vec3(0, 0, 1));
}

// Renders the cube
void Cube::Draw(Shader &shader) const
{
    shader.Bind();
    shader.SetUniformMat4f("u_ModelMatrix", modelMatrix);
    texture.Bind(); // Bind texture before drawing

    vao.Bind();
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    vao.Unbind();
}

// Rotates the cube around an axis
void Cube::Rotate(glm::vec3 axis, float angle)
{
    rotation += axis * angle;
    UpdateFaceMapping(axis, angle);
    UpdateModelMatrix();
}

void Cube::clearRotation()
{
    rotation = glm::round(glm::mod(rotation, 90.0f));
}


void Cube::UpdateFaceMapping(const glm::vec3& axis, float angle) {
    // Initialize a new mapping as the current faceMapping
    std::array<int, 6> newMapping = faceMapping;

    if (axis == glm::vec3(0, 1, 0)) { // Rotation around Y-axis
        if (angle > 0) { // Clockwise
            newMapping = {3, 2, 0, 1, 4, 5}; // Front -> Right, Right -> Back, etc.
        } else { // Counterclockwise
            newMapping = {2, 3, 1, 0, 4, 5}; // Front -> Left, Left -> Back, etc.
        }
    } else if (axis == glm::vec3(1, 0, 0)) { // Rotation around X-axis
        if (angle > 0) { // Clockwise
            newMapping = {5, 4, 2, 3, 0, 1}; // Top -> Back, Bottom -> Front, etc.
        } else { // Counterclockwise
            newMapping = {4, 5, 2, 3, 1, 0}; // Top -> Front, Bottom -> Back, etc.
        }
    } else if (axis == glm::vec3(0, 0, 1)) { // Rotation around Z-axis
        if (angle > 0) { // Clockwise
            newMapping = {0, 1, 5, 4, 2, 3}; // Left -> Top, Top -> Right, etc.
        } else { // Counterclockwise
            newMapping = {0, 1, 4, 5, 3, 2}; // Left -> Bottom, Bottom -> Right, etc.
        }
    }

    // Apply the updated mapping
    faceMapping = newMapping;
}


// Getters
glm::vec3 Cube::GetPosition() const { return position; }
void Cube::setPosition(glm::vec3 newPosition)
{
    position = newPosition;
}
glm::vec3 Cube::GetRotation() const { return rotation; }
glm::mat4 Cube::GetModelMatrix() const { return modelMatrix; }

void Cube::addRotation(glm::vec3 axis, float angle)
{
    totalRotation += axis * angle;
    if (totalRotation.x < 0)
    {
        totalRotation.x += 360;
    }
    if (totalRotation.x > 360)
    {
        totalRotation.x -= 360;
    }
    if (totalRotation.y < 0)
    {
        totalRotation.y += 360;
    }
    if (totalRotation.y > 360)
    {
        totalRotation.y -= 360;
    }
        if (totalRotation.z < 0)
    {
        totalRotation.z += 360;
    }
    if (totalRotation.z > 360)
    {
        totalRotation.z -= 360;
    }
}
glm::vec3 Cube::getRotationAngle()
{
    return totalRotation;
}
