#include "RubikCube.h"

RubikCube::RubikCube(int size, const std::string &texturePath) : size(size), texturePath(texturePath)
{
    Initialize();
}

void RubikCube::Initialize()
{
    cubes.clear();
    float spacing = 1.12f; // Try adjusting this if needed

    for (int x = 0; x < size; ++x)
    {
        for (int y = 0; y < size; ++y)
        {
            for (int z = 0; z < size; ++z)
            {
                glm::vec3 position = glm::vec3(
                    (x - size / 2.0f + 0.5f) * spacing,
                    (y - size / 2.0f + 0.5f) * spacing,
                    (z - size / 2.0f + 0.5f) * spacing);

                // Print debug info
                std::cout << "Creating Cube at: " << position.x << ", " << position.y << ", " << position.z << std::endl;

                cubes.emplace_back(position, texturePath);
            }
        }
    }
}

void RubikCube::Draw(Shader &shader) const
{
    for (const Cube &cube : cubes)
    {
        cube.Draw(shader);
    }
}

void RubikCube::RotateFace(int faceIndex, bool clockwise)
{
    float angle = clockwise ? 90.0f : -90.0f;

    for (int id : GetFaceIndices(faceIndex))
    {
        cubes[id].Rotate(GetFaceAxis(faceIndex), angle);
    }
}

std::vector<int> RubikCube::GetFaceIndices(int faceIndex)
{
    std::vector<int> indices;
    for (int i = 0; i < cubes.size(); ++i)
    {
        const glm::vec3 &pos = cubes[i].GetPosition();
        switch (faceIndex)
        {
        case 0:
            if (pos.x > size / 2.0f - 1.0f)
                indices.push_back(i);
            break; // Right face
        case 1:
            if (pos.x < -size / 2.0f + 1.0f)
                indices.push_back(i);
            break; // Left face
        case 2:
            if (pos.y > size / 2.0f - 1.0f)
                indices.push_back(i);
            break; // Top face
        case 3:
            if (pos.y < -size / 2.0f + 1.0f)
                indices.push_back(i);
            break; // Bottom face
        case 4:
            if (pos.z > size / 2.0f - 1.0f)
                indices.push_back(i);
            break; // Front face
        case 5:
            if (pos.z < -size / 2.0f + 1.0f)
                indices.push_back(i);
            break; // Back face
        }
    }
    return indices;
}

glm::vec3 RubikCube::GetFaceAxis(int faceIndex) const
{
    switch (faceIndex)
    {
    case 0:
    case 1:
        return glm::vec3(1, 0, 0); // X-axis for left/right faces
    case 2:
    case 3:
        return glm::vec3(0, 1, 0); // Y-axis for top/bottom faces
    case 4:
    case 5:
        return glm::vec3(0, 0, 1); // Z-axis for front/back faces
    default:
        return glm::vec3(0, 0, 0);
    }
}
