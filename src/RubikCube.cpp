#include "RubikCube.h"
#include <glm/gtc/matrix_transform.hpp>

RubikCube::RubikCube(int size) : size(size)
{
    Initialize();
}

void RubikCube::Initialize()
{
    cubes.clear();
    int id = 0;
    float spacing = 1.1f; // Space between cubes
    for (int x = 0; x < size; ++x)
    {
        for (int y = 0; y < size; ++y)
        {
            for (int z = 0; z < size; ++z)
            {
                glm::vec3 position = glm::vec3(
                    (x - size / 2) * spacing,
                    (y - size / 2) * spacing,
                    (z - size / 2) * spacing);
                cubes.emplace_back(position, id++);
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
    // Placeholder: Implement logic to rotate a specific face
    // This should update the affected cubes' rotations properly
}

void RubikCube::Update()
{
    // Update all cubes if necessary (e.g., animation support)
}

std::vector<int> RubikCube::GetFaceIndices(int faceIndex)
{
    // Placeholder: Return indices of cubes belonging to a specific face
    return {};
}

bool RubikCube::IsRotationAllowed(int faceIndex) const
{
    return !rotationLocked[faceIndex];
}

void RubikCube::SelectCube(int id)
{
    // Placeholder: Logic to select a cube based on its ID
}

void RubikCube::MoveSelectedCube(glm::vec3 direction)
{
    // Placeholder: Logic to move the selected cube if applicable
}
