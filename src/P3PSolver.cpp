#include "P3PSolver.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include <cmath>
#include <algorithm>
#include <iostream>
#include <iomanip>

// ============================================================================
// CONSTANTS
// ============================================================================
namespace {
    constexpr float VIEWPORT_WIDTH = 640.0f;   // Half of 1280
    constexpr float VIEWPORT_HEIGHT = 720.0f;
}



// ============================================================================
// PUBLIC METHODS
// ============================================================================
std::vector<P3PSolver::Solution> P3PSolver::SolveEPNP(
    const std::vector<glm::vec3>& points3D,
    const std::vector<glm::vec2>& points2D,
    float fov
) {
    std::vector<Solution> solutions;

    // Validate input
    if (points3D.size() < 4 || points2D.size() != points3D.size()) {
        std::cout << "ERROR: EPNP requires at least 4 points. Got " 
                  << points3D.size() << " 3D points and " << points2D.size() << " 2D points." << std::endl;
        return solutions;
    }
    
    // Convert GLM data to OpenCV format
    cv::Mat objPts = GLMVec3ToOpenCV(points3D);

    // Convert OpenGL pixel coordinates to OpenCV format (top-left origin)
    std::vector<glm::vec2> convertedPoints;
    convertedPoints.reserve(points2D.size());
    for (const auto& point : points2D) {
        float u = point.x;  // X coordinate is correct
        float v = VIEWPORT_HEIGHT - point.y;  // Flip Y for OpenCV (OpenGL bottom-left vs OpenCV top-left)
        convertedPoints.emplace_back(u, v);
    }

    cv::Mat imgPts = GLMVec2ToOpenCV(convertedPoints);

    // Calculate camera intrinsic parameters
    float focalLength = VIEWPORT_HEIGHT / (2.0f * tan(fov / 2.0f));
    float fx = focalLength;
    float fy = focalLength;
    float cx = (VIEWPORT_WIDTH - 1) / 2.0f;
    float cy = (VIEWPORT_HEIGHT - 1) / 2.0f;

    cv::Mat K = (cv::Mat_<double>(3,3) << 
        fx, 0,  cx,
        0,  fy, cy,
        0,  0,  1
    );

    // No lens distortion
    cv::Mat distCoeffs = cv::Mat::zeros(5, 1, CV_64F);
    
    // Solve PnP problem using EPNP algorithm
    cv::Mat rvec, tvec;
    bool success = cv::solvePnP(objPts, imgPts, K, distCoeffs, rvec, tvec, false, cv::SOLVEPNP_EPNP);
    
    if (!success) {
        std::cout << "solvePnP failed to find solution" << std::endl;
        return solutions;
    }
    

    // Convert OpenCV coordinate system to OpenGL coordinate system
    cv::Mat rotationMatrix;
    cv::Rodrigues(rvec, rotationMatrix);
    
    // Coordinate system conversion matrix (OpenCV to OpenGL)
    cv::Mat conversionMatrix = (cv::Mat_<double>(3,3) << 
        1,  0,  0,
        0, -1,  0,
        0,  0, -1
    );
    
    cv::Mat glRotation = conversionMatrix * rotationMatrix;
    cv::Mat glTranslation = conversionMatrix * tvec;
    
    // Convert to GLM format
    glm::mat3 rotationGLM;
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            rotationGLM[col][row] = static_cast<float>(glRotation.at<double>(row, col));
        }
    }
    
    glm::vec3 translationGLM(
        static_cast<float>(glTranslation.at<double>(0)),
        static_cast<float>(glTranslation.at<double>(1)),
        static_cast<float>(glTranslation.at<double>(2))
    );
    
    // Create solution
    Solution solution;
    
    // Calculate camera position: C = -R^T * t
    solution.position = -(glm::transpose(rotationGLM) * translationGLM);
    solution.rotation = glm::quat_cast(rotationGLM);
    solution.error = ComputeError(solution.position, solution.rotation, points3D, points2D, fov);
    
    solutions.push_back(solution);
    
    return solutions;
}

// ============================================================================
// PRIVATE METHODS
// ============================================================================
float P3PSolver::ComputeError(
    const glm::vec3& position,
    const glm::quat& rotation,
    const std::vector<glm::vec3>& points3D, 
    const std::vector<glm::vec2>& points2D,
    float fov
) {
    float totalError = 0.0f;
    
    // Convert 2D points from OpenGL viewport coordinates to OpenCV format
    std::vector<glm::vec2> convertedPoints2D;
    convertedPoints2D.reserve(points2D.size());
    
    for (const auto& point : points2D) {
        float pixelX = point.x;  // X coordinate is already correct
        float pixelY = VIEWPORT_HEIGHT - point.y;  // Flip Y for OpenCV coordinate system
        convertedPoints2D.emplace_back(pixelX, pixelY);
    }
    
    // Calculate reprojection error for all points
    for (size_t i = 0; i < points3D.size(); ++i) {
        glm::vec2 projected = ProjectPoint(points3D[i], position, rotation, fov);
        glm::vec2 difference = projected - convertedPoints2D[i];
        float pointError = glm::dot(difference, difference);
        totalError += pointError;
    }
    
    return totalError / static_cast<float>(points3D.size());
}

glm::vec2 P3PSolver::ProjectPoint(
    const glm::vec3& point3D,
    const glm::vec3& cameraPosition,
    const glm::quat& cameraRotation,
    float fov
) {
    // Calculate focal length from field of view
    float focalLength = VIEWPORT_HEIGHT / (2.0f * tan(fov / 2.0f));

    // Transform point to camera space
    glm::vec3 pointCameraSpace = glm::rotate(cameraRotation, point3D - cameraPosition);
    
    // Check if point is behind camera (OpenGL: camera looks down -Z)
    if (pointCameraSpace.z >= 0.0f) {
        return glm::vec2(-1.0f, -1.0f); // Invalid projection - point behind camera
    }
    
    // Project using perspective projection (OpenGL coordinate system: camera looks down -Z)
    float x = pointCameraSpace.x / (-pointCameraSpace.z) * focalLength;
    float y = pointCameraSpace.y / (-pointCameraSpace.z) * focalLength;
    
    // Convert to pixel coordinates (OpenCV format)
    // OpenCV uses top-left origin, so we need to flip Y
    float pixelX = x + (VIEWPORT_WIDTH / 2.0f);   // Add principal point X
    float pixelY = (VIEWPORT_HEIGHT / 2.0f) - y;  // Flip Y and add principal point Y
    
    return glm::vec2(pixelX, pixelY);
}

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================
glm::quat P3PSolver::OpenCVToGLMQuat(const cv::Mat& rotationMatrix) {
    // Convert OpenCV rotation matrix to GLM matrix
    glm::mat3 glmMatrix;
    
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            glmMatrix[col][row] = static_cast<float>(rotationMatrix.at<double>(row, col));
        }
    }
    
    return glm::quat_cast(glmMatrix);
}

cv::Mat P3PSolver::GLMVec3ToOpenCV(const std::vector<glm::vec3>& points3D) {
    cv::Mat mat(static_cast<int>(points3D.size()), 3, CV_64F);
    
    for (size_t i = 0; i < points3D.size(); ++i) {
        mat.at<double>(static_cast<int>(i), 0) = static_cast<double>(points3D[i].x);
        mat.at<double>(static_cast<int>(i), 1) = static_cast<double>(points3D[i].y);
        mat.at<double>(static_cast<int>(i), 2) = static_cast<double>(points3D[i].z);
    }
    
    return mat;
}

cv::Mat P3PSolver::GLMVec2ToOpenCV(const std::vector<glm::vec2>& points2D) {
    cv::Mat mat(static_cast<int>(points2D.size()), 2, CV_64F);
    
    for (size_t i = 0; i < points2D.size(); ++i) {
        mat.at<double>(static_cast<int>(i), 0) = static_cast<double>(points2D[i].x);
        mat.at<double>(static_cast<int>(i), 1) = static_cast<double>(points2D[i].y);
    }
    
    return mat;
} 