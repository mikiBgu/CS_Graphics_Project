#include "Cube.h"
#include "VertexBufferLayout.h"
#include <glm/gtc/matrix_transform.hpp>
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
Cube::Cube(glm::vec3 position, const std::string &texturePath, Shader &shader)
    : position(position), rotation(0.0f), modelMatrix(1.0f),
      vbo(vertices, sizeof(vertices)), ebo(indices, sizeof(indices)), texture(texturePath)
{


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

    modelMatrix = glm::translate(glm::mat4(1.0f), position - glm::vec3(0.5f));
    shader.Bind();
    shader.SetUniformMat4f("u_ModelMatrix", modelMatrix);

}

// Destructor
Cube::~Cube() {}

// Updates the model transformation matrix
void Cube::UpdateModelMatrix(glm::vec3 axis)
{

    //glm::vec3 pivot = glm::vec3(0.25f, 0.0f, 0.0f);  // Center of the entire Rubik's Cube

    //glm::mat4 translateToPivot = glm::translate(glm::mat4(1.0f), -pivot);
    glm::mat4 rotateAroundPivot = glm::rotate(glm::mat4(1.0f), glm::radians(glm::dot(rotation, axis)), axis);
    //glm::mat4 translateBack = glm::translate(glm::mat4(1.0f), pivot);

    modelMatrix = rotateAroundPivot * glm::translate(glm::mat4(1.0f), position - glm::vec3(0.5f));

}

// Renders the cube
void Cube::Draw(Shader &shader, Camera &camera) const
{

    glm::mat4 proj = camera.GetProjectionMatrix();
    glm::mat4 view = camera.GetViewMatrix();


    glm::mat4 mvp = proj * view * modelMatrix;

    shader.Bind();
    shader.SetUniformMat4f("u_MVP", mvp);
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

// Getters
glm::vec3 Cube::GetPosition() const { return position; }
void Cube::setPosition(glm::vec3 newPosition)
{
    position = newPosition;
}
glm::vec3 Cube::GetRotation() const { return rotation; }
glm::mat4 Cube::GetModelMatrix() const { return modelMatrix; }

