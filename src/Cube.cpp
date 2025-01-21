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
Cube::Cube(glm::vec3 position, const std::string &texturePath)
    : position(position), rotation(0.0f), modelMatrix(1.0f),
      vbo(vertices, sizeof(vertices)), ebo(indices, sizeof(indices)), texture(texturePath)
{
    //faceMapping = {0, 1, 2, 3, 4, 5};
    faceColors = {
        glm::vec3(1, 1, 1), // Top (White)
        glm::vec3(1, 1, 0), // Bottom (Yellow)
        glm::vec3(1, 0, 0), // Left (Red)
        glm::vec3(0, 1, 0), // Right (Green)
        glm::vec3(0, 0, 1), // Front (Blue)
        glm::vec3(1, 0.5, 0) // Back (Orange)
    };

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

    modelMatrix = glm::translate(modelMatrix, position);

    // UpdateModelMatrix(glm::vec3(1,0,0));
    // UpdateModelMatrix(glm::vec3(0,1,0));
    // UpdateModelMatrix(glm::vec3(0,0,1));
}

// Destructor
Cube::~Cube() {}

// Updates the model transformation matrix
void Cube::UpdateModelMatrix(glm::vec3 axis)
{
    // // Reset the model matrix to the identity matrix
    modelMatrix = glm::mat4(1.0f);

    // // // Apply translation to the position
    modelMatrix = glm::translate(modelMatrix, position);

    // // Apply rotation around the local axes
    // modelMatrix = glm::rotate(modelMatrix, glm::radians(glm::dot(rotation, axis)), axis);

    //modelMatrix = glm::mat4(1.0f);

    // Move the cube to the origin

    // Apply rotation
    modelMatrix = glm::rotate(modelMatrix, glm::radians(glm::dot(rotation, axis)), axis);

    // Move the cube back to its position
    //modelMatrix = glm::translate(modelMatrix, -position);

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

// Getters
glm::vec3 Cube::GetPosition() const { return position; }
void Cube::setPosition(glm::vec3 newPosition)
{
    position = newPosition;
}
glm::vec3 Cube::GetRotation() const { return rotation; }
glm::mat4 Cube::GetModelMatrix() const { return modelMatrix; }


std::array<glm::vec3, 6> Cube::GetColors() const {
    return faceColors;
}

void Cube::UpdateVertexColors() {
    std::vector<float> vertices = {
        // Position      // Color (from faceColors)  // TexCoords
        -0.5f, -0.5f, -0.5f,  faceColors[5].r, faceColors[5].g, faceColors[5].b,  0.0f, 0.0f, // Back
         0.5f, -0.5f, -0.5f,  faceColors[5].r, faceColors[5].g, faceColors[5].b,  1.0f, 0.0f, 
         0.5f,  0.5f, -0.5f,  faceColors[5].r, faceColors[5].g, faceColors[5].b,  1.0f, 1.0f, 
        -0.5f,  0.5f, -0.5f,  faceColors[5].r, faceColors[5].g, faceColors[5].b,  0.0f, 1.0f,

        -0.5f, -0.5f,  0.5f,  faceColors[4].r, faceColors[4].g, faceColors[4].b,  0.0f, 0.0f, // Front
         0.5f, -0.5f,  0.5f,  faceColors[4].r, faceColors[4].g, faceColors[4].b,  1.0f, 0.0f, 
         0.5f,  0.5f,  0.5f,  faceColors[4].r, faceColors[4].g, faceColors[4].b,  1.0f, 1.0f, 
        -0.5f,  0.5f,  0.5f,  faceColors[4].r, faceColors[4].g, faceColors[4].b,  0.0f, 1.0f,

        // Add similar blocks for Left, Right, Top, Bottom...
    };

    //glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(float), vertices.data());
}


void Cube::SetColors(const std::array<glm::vec3, 6> &colors) {
    faceColors = colors;
    UpdateVertexColors();
}