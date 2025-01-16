#include "Cube.h"
#include "VertexBufferLayout.h"
#include <glm/gtc/matrix_transform.hpp>

// Cube vertex data (positions, colors, texture coordinates)
// static const float vertices[] = {
//     // Positions          // Colors (all white)  // Texture Coords
//     // Front face (all vertices white)
//     -0.5f, -0.5f, 0.5f,  1.0f, 1.0f, 1.0f,     0.0f, 0.0f,
//     0.5f, -0.5f, 0.5f,   1.0f, 1.0f, 1.0f,     1.0f, 0.0f,
//     0.5f, 0.5f, 0.5f,    1.0f, 1.0f, 1.0f,     1.0f, 1.0f,
//     -0.5f, 0.5f, 0.5f,   1.0f, 1.0f, 1.0f,     0.0f, 1.0f,

//     // Back face (all vertices white)
//     -0.5f, -0.5f, -0.5f, 1.0f, 1.0f, 1.0f,     0.0f, 0.0f,
//     0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,     1.0f, 0.0f,
//     0.5f, 0.5f, -0.5f,   1.0f, 1.0f, 1.0f,     1.0f, 1.0f,
//     -0.5f, 0.5f, -0.5f,  1.0f, 1.0f, 1.0f,     0.0f, 1.0f,

//     // Left face (all vertices white)
//     -0.5f, -0.5f, -0.5f, 1.0f, 1.0f, 1.0f,     0.0f, 0.0f,
//     -0.5f, -0.5f, 0.5f,  1.0f, 1.0f, 1.0f,     1.0f, 0.0f,
//     -0.5f, 0.5f, 0.5f,   1.0f, 1.0f, 1.0f,     1.0f, 1.0f,
//     -0.5f, 0.5f, -0.5f,  1.0f, 1.0f, 1.0f,     0.0f, 1.0f,

//     // Right face (all vertices white)
//     0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,     0.0f, 0.0f,
//     0.5f, -0.5f, 0.5f,   1.0f, 1.0f, 1.0f,     1.0f, 0.0f,
//     0.5f, 0.5f, 0.5f,    1.0f, 1.0f, 1.0f,     1.0f, 1.0f,
//     0.5f, 0.5f, -0.5f,   1.0f, 1.0f, 1.0f,     0.0f, 1.0f,

//     // Top face (all vertices white)
//     -0.5f, 0.5f, -0.5f,  1.0f, 1.0f, 1.0f,     0.0f, 0.0f,
//     0.5f, 0.5f, -0.5f,   1.0f, 1.0f, 1.0f,     1.0f, 0.0f,
//     0.5f, 0.5f, 0.5f,    1.0f, 1.0f, 1.0f,     1.0f, 1.0f,
//     -0.5f, 0.5f, 0.5f,   1.0f, 1.0f, 1.0f,     0.0f, 1.0f,

//     // Bottom face (all vertices white)
//     -0.5f, -0.5f, -0.5f, 1.0f, 1.0f, 1.0f,     0.0f, 0.0f,
//     0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,     1.0f, 0.0f,
//     0.5f, -0.5f, 0.5f,   1.0f, 1.0f, 1.0f,     1.0f, 1.0f,
//     -0.5f, -0.5f, 0.5f,  1.0f, 1.0f, 1.0f,     0.0f, 1.0f
// };

static const float vertices[] = {
    // Positions          // Colors (different for each face)  // Texture Coords
    // Front face (Red)
    -0.5f, -0.5f, 0.5f,  1.0f, 0.0f, 0.0f,  0.0f, 0.0f,
    0.5f, -0.5f, 0.5f,   1.0f, 0.0f, 0.0f,  1.0f, 0.0f,
    0.5f, 0.5f, 0.5f,    1.0f, 0.0f, 0.0f,  1.0f, 1.0f,
    -0.5f, 0.5f, 0.5f,   1.0f, 0.0f, 0.0f,  0.0f, 1.0f,

    // Back face (Green)
    -0.5f, -0.5f, -0.5f, 0.0f, 1.0f, 0.0f,  0.0f, 0.0f,
    0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 0.0f,  1.0f, 0.0f,
    0.5f, 0.5f, -0.5f,   0.0f, 1.0f, 0.0f,  1.0f, 1.0f,
    -0.5f, 0.5f, -0.5f,  0.0f, 1.0f, 0.0f,  0.0f, 1.0f,

    // Left face (Blue)
    -0.5f, -0.5f, -0.5f, 0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
    -0.5f, -0.5f, 0.5f,  0.0f, 0.0f, 1.0f,  1.0f, 0.0f,
    -0.5f, 0.5f, 0.5f,   0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
    -0.5f, 0.5f, -0.5f,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f,

    // Right face (Yellow)
    0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 0.0f,  0.0f, 0.0f,
    0.5f, -0.5f, 0.5f,   1.0f, 1.0f, 0.0f,  1.0f, 0.0f,
    0.5f, 0.5f, 0.5f,    1.0f, 1.0f, 0.0f,  1.0f, 1.0f,
    0.5f, 0.5f, -0.5f,   1.0f, 1.0f, 0.0f,  0.0f, 1.0f,

    // Top face (Magenta)
    -0.5f, 0.5f, -0.5f,  1.0f, 0.0f, 1.0f,  0.0f, 0.0f,
    0.5f, 0.5f, -0.5f,   1.0f, 0.0f, 1.0f,  1.0f, 0.0f,
    0.5f, 0.5f, 0.5f,    1.0f, 0.0f, 1.0f,  1.0f, 1.0f,
    -0.5f, 0.5f, 0.5f,   1.0f, 0.0f, 1.0f,  0.0f, 1.0f,

    // Bottom face (Cyan)
    -0.5f, -0.5f, -0.5f, 0.0f, 1.0f, 1.0f,  0.0f, 0.0f,
    0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 1.0f,  1.0f, 0.0f,
    0.5f, -0.5f, 0.5f,   0.0f, 1.0f, 1.0f,  1.0f, 1.0f,
    -0.5f, -0.5f, 0.5f,  0.0f, 1.0f, 1.0f,  0.0f, 1.0f
};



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

    UpdateModelMatrix(glm::vec3(1,0,0));
    UpdateModelMatrix(glm::vec3(0,1,0));
    UpdateModelMatrix(glm::vec3(0,0,1));
}

// Destructor
Cube::~Cube() {}

// Updates the model transformation matrix
void Cube::UpdateModelMatrix(glm::vec3 axis)
{
    // Reset the model matrix to the identity matrix
    modelMatrix = glm::mat4(1.0f);

    // Apply translation to the position
    modelMatrix = glm::translate(modelMatrix, position);

    // Apply rotation around the local axes
    modelMatrix = glm::rotate(modelMatrix, glm::radians(glm::dot(rotation, axis)), axis);
    // modelMatrix = glm::rotate(modelMatrix, glm::radians(rotation.y), glm::vec3(0, 1, 0));
    // modelMatrix = glm::rotate(modelMatrix, glm::radians(rotation.z), glm::vec3(0, 0, 1));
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
    UpdateModelMatrix(axis);
}

void Cube::clearRotation()
{
    rotation = glm::round(glm::mod(rotation, 360.0f));
}


// Getters
glm::vec3 Cube::GetPosition() const { return position; }
void Cube::setPosition(glm::vec3 newPosition)
{
    position = newPosition;
}
glm::vec3 Cube::GetRotation() const { return rotation; }
glm::mat4 Cube::GetModelMatrix() const { return modelMatrix; }

