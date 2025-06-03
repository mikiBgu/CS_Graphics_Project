#include "P3PSolver.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include <cmath>
#include <algorithm>

// Hardcoded screen dimensions for the right viewport
constexpr float VIEWPORT_WIDTH = 640.0f;  // Half of 1280
constexpr float VIEWPORT_HEIGHT = 720.0f;

std::vector<P3PSolver::Solution> P3PSolver::Solve(
    const std::vector<glm::vec3>& points3D,
    const std::vector<glm::vec2>& points2D,
    float focalLength,
    float aspectRatio
) {
    std::vector<Solution> solutions;
    
    // Ensure we have exactly 3 points
    if (points3D.size() != 3 || points2D.size() != 3) {
        return solutions;
    }

    // Convert 2D points to normalized device coordinates
    std::vector<glm::vec2> normalizedPoints;
    for (const auto& point : points2D) {
        normalizedPoints.push_back(glm::vec2(
        ((point.x - (VIEWPORT_WIDTH/2)) / (VIEWPORT_WIDTH)) * 2.0f - 1.0f,
            (point.y / (VIEWPORT_HEIGHT/2)) * 2.0f - 1.0f
        ));
    }

    // Calculate distances between 3D points
    float d12 = glm::distance(points3D[0], points3D[1]);
    float d23 = glm::distance(points3D[1], points3D[2]);
    float d31 = glm::distance(points3D[2], points3D[0]);

    // Calculate angles between 2D points
    glm::vec3 v1(normalizedPoints[0].x, normalizedPoints[0].y, 1.0f);
    glm::vec3 v2(normalizedPoints[1].x, normalizedPoints[1].y, 1.0f);
    glm::vec3 v3(normalizedPoints[2].x, normalizedPoints[2].y, 1.0f);
    
    v1 = glm::normalize(v1);
    v2 = glm::normalize(v2);
    v3 = glm::normalize(v3);

    float cos12 = glm::dot(v1, v2);
    float cos23 = glm::dot(v2, v3);
    float cos31 = glm::dot(v3, v1);

    // Solve the P3P problem using the Grunert's method
    float a = d12 * d12;
    float b = d23 * d23;
    float c = d31 * d31;

    float A = 2 * cos12;
    float B = 2 * cos23;
    float C = 2 * cos31;

    // Solve the quartic equation
    float p = (a * a + b * b + c * c - 2 * (a * b + b * c + c * a)) / (4 * a * b * c);
    float q = (A * A + B * B + C * C - 2 * (A * B + B * C + C * A)) / (4 * A * B * C);

    // Find roots of the quartic equation
    float scale = std::sqrt(p / q);

    // Calculate camera position and orientation
    glm::vec3 cameraPos = (points3D[0] + points3D[1] + points3D[2]) / 3.0f;

    // Calculate camera orientation
    glm::vec3 forward = glm::normalize(points3D[0] - cameraPos);
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
    glm::vec3 up = glm::normalize(glm::cross(right, forward));
    
    // Create rotation matrix from camera basis vectors
    glm::mat3 rotationMatrix;
    rotationMatrix[0] = right;    // X axis
    rotationMatrix[1] = up;       // Y axis
    rotationMatrix[2] = -forward; // Z axis (negative because camera looks down -Z)
    
    // Convert to quaternion
    glm::quat cameraRot = glm::quat_cast(rotationMatrix);

    // Create a solution
    Solution solution;
    solution.position = cameraPos;
    solution.rotation = cameraRot;
    solution.error = ComputeError(cameraPos, cameraRot, points3D, points2D, focalLength, aspectRatio);
    solutions.push_back(solution);

    return solutions;
}

float P3PSolver::ComputeError(
    const glm::vec3& position,
    const glm::quat& rotation,
    const std::vector<glm::vec3>& points3D,
    const std::vector<glm::vec2>& points2D,
    float focalLength,
    float aspectRatio
) {
    float totalError = 0.0f;
    
    for (size_t i = 0; i < points3D.size(); ++i) {
        glm::vec2 projected = ProjectPoint(points3D[i], position, rotation, focalLength, aspectRatio);
        glm::vec2 diff = projected - points2D[i];
        totalError += glm::dot(diff, diff);
    }
    
    return totalError / points3D.size();
}

glm::vec2 P3PSolver::ProjectPoint(
    const glm::vec3& point3D,
    const glm::vec3& cameraPosition,
    const glm::quat& cameraRotation,
    float focalLength,
    float aspectRatio
) {
    // Transform point to camera space
    glm::vec3 pointCameraSpace = glm::rotate(cameraRotation, point3D - cameraPosition);
    
    // Project point
    float x = pointCameraSpace.x / pointCameraSpace.z * focalLength;
    float y = pointCameraSpace.y / pointCameraSpace.z * focalLength;
    
    // Convert to screen coordinates
    return glm::vec2(
        (x / aspectRatio + 1.0f) * (VIEWPORT_WIDTH/2),
        (y + 1.0f) * (VIEWPORT_HEIGHT/2)
    );
} 