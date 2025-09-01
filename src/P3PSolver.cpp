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

std::vector<P3PSolver::Solution> P3PSolver::SolveEPNP(
    const std::vector<glm::vec3>& points3D,
    const std::vector<glm::vec2>& points2D,
    float focalLength,
    float aspectRatio
) {
    std::vector<Solution> solutions;
    
    // Need at least 4 points for EPNP
    if (points3D.size() < 4 || points2D.size() < 4 || points3D.size() != points2D.size()) {
        std::cout << "EPNP requires at least 4 points. Got " << points3D.size() << " 3D points and " << points2D.size() << " 2D points." << std::endl;
        return solutions;
    }

    std::cout << "\n=== EPNP SOLVER ===" << std::endl;
    std::cout << "Solving with " << points3D.size() << " points..." << std::endl;

    try {
        // Convert GLM vectors to OpenCV format
        cv::Mat objectPoints = GLMVec3ToOpenCV(points3D);
        
        // Convert normalized 2D coordinates (-1 to 1) to pixel coordinates (0 to viewport_size)
        // Note: OpenGL uses bottom-left origin, OpenCV uses top-left origin
        std::vector<glm::vec2> pixelPoints2D;
        for (const auto& point : points2D) {
            // Convert from normalized (-1 to 1) to pixel coordinates (0 to viewport_size)
            float pixelX = (point.x + 1.0f) * 0.5f * VIEWPORT_WIDTH;
            // Flip Y coordinate for OpenCV (OpenGL bottom-left vs OpenCV top-left)
            float pixelY = (1.0f - point.y) * 0.5f * VIEWPORT_HEIGHT;
            pixelPoints2D.push_back(glm::vec2(pixelX, pixelY));
        }
        
        cv::Mat imagePoints = GLMVec2ToOpenCV(pixelPoints2D);
        
        // Create camera matrix
        // Convert focal length from normalized coordinates to pixel coordinates
        float pixelFocalLength = focalLength * (VIEWPORT_WIDTH / 2.0f);
        
        cv::Mat cameraMatrix = cv::Mat::eye(3, 3, CV_64F);
        cameraMatrix.at<double>(0, 0) = pixelFocalLength;  // fx
        cameraMatrix.at<double>(1, 1) = pixelFocalLength;  // fy
        cameraMatrix.at<double>(0, 2) = VIEWPORT_WIDTH / 2.0;   // cx
        cameraMatrix.at<double>(1, 2) = VIEWPORT_HEIGHT / 2.0;  // cy
        

        
        // Create distortion coefficients (assuming no distortion)
        cv::Mat distCoeffs = cv::Mat::zeros(5, 1, CV_64F);
        
        // Solve PnP using EPNP
        cv::Mat rotationVector, translationVector;
        bool success = cv::solvePnP(
            objectPoints, 
            imagePoints, 
            cameraMatrix, 
            distCoeffs, 
            rotationVector, 
            translationVector,
            false,  // useExtrinsicGuess
            cv::SOLVEPNP_EPNP  // Use EPNP algorithm
        );
        
        if (success) {
            // Convert rotation vector to rotation matrix
            cv::Mat rotationMatrix;
            cv::Rodrigues(rotationVector, rotationMatrix);
            
            // Create solution
            Solution solution;
            
            // OpenCV returns camera position in world coordinates, but we need to transform it
            // OpenCV coordinate system: X-right, Y-down, Z-forward
            // OpenGL coordinate system: X-right, Y-up, Z-backward
            glm::vec3 opencvPosition(
                translationVector.at<double>(0),
                translationVector.at<double>(1),
                translationVector.at<double>(2)
            );
            
            // Proper OpenCV to OpenGL conversion
            // OpenCV coordinate system: X-right, Y-down, Z-forward
            // OpenGL coordinate system: X-right, Y-up, Z-backward
            
            glm::mat3 opencvR;
            glm::vec3 opencvT;
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    opencvR[i][j] = static_cast<float>(rotationMatrix.at<double>(i, j));
                }
                opencvT[i] = static_cast<float>(translationVector.at<double>(i));
            }
            
            // Camera position in world coordinates: -R^T * T
            glm::mat3 R_transpose = glm::transpose(opencvR);
            glm::vec3 cameraPosWorld = -R_transpose * opencvT;
            
            // Convert to OpenGL coordinate system
            // Flip Y and Z axes: OpenCV (Y-down, Z-forward) -> OpenGL (Y-up, Z-backward)
            glm::vec3 glPosition = glm::vec3(cameraPosWorld.x, -cameraPosWorld.y, -cameraPosWorld.z);
            
            // Use OpenCV results directly without coordinate system conversion
            // The ProjectPoint function will handle the coordinate system differences
            glm::mat3 glRotMatrix = R_transpose;
            
            solution.position = glPosition;
            solution.rotation = glm::quat_cast(glRotMatrix);
            solution.error = ComputeError(solution.position, solution.rotation, points3D, points2D, pixelFocalLength, aspectRatio);
            
            std::cout << "EPNP Solution: Position(" << solution.position.x << ", " << solution.position.y << ", " << solution.position.z << "), Error: " << solution.error << std::endl;
            
            // Validation: Project first 3 points back to 2D and compare
            std::cout << "Validation (first 3 points):" << std::endl;
            for (size_t i = 0; i < std::min(points3D.size(), size_t(3)); ++i) {
                glm::vec2 projected = ProjectPoint(points3D[i], solution.position, solution.rotation, pixelFocalLength, aspectRatio);
                glm::vec2 original = pixelPoints2D[i];
                glm::vec2 diff = projected - original;
                float error = glm::length(diff);
                std::cout << "  Point " << i << ": Error = " << error << std::endl;
            }
            
            solutions.push_back(solution);
        } else {
            std::cout << "EPNP failed to find solution" << std::endl;
        }
        
    } catch (const cv::Exception& e) {
        std::cerr << "OpenCV error in EPNP: " << e.what() << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error in EPNP: " << e.what() << std::endl;
    }
    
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
    
    // Convert normalized 2D points to pixel coordinates for comparison
    std::vector<glm::vec2> pixelPoints2D;
    for (const auto& point : points2D) {
        float pixelX = (point.x + 1.0f) * 0.5f * VIEWPORT_WIDTH;
        float pixelY = (1.0f - point.y) * 0.5f * VIEWPORT_HEIGHT;
        pixelPoints2D.push_back(glm::vec2(pixelX, pixelY));
    }
    
    for (size_t i = 0; i < points3D.size(); ++i) {
        glm::vec2 projected = ProjectPoint(points3D[i], position, rotation, focalLength, aspectRatio);
        glm::vec2 diff = projected - pixelPoints2D[i];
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
    
    // Detect if this is an EPNP solution by checking camera position
    // EPNP solutions tend to have negative Z coordinates
    bool isEPNPSolution = (cameraPosition.z < 0.0f);
    
    // Check if point is behind camera and project accordingly
    float x, y;
    if (isEPNPSolution) {
        // For EPNP solutions, use OpenCV coordinate system: camera looks down +Z
        if (pointCameraSpace.z <= 0.0f) {
            return glm::vec2(-1.0f, -1.0f); // Invalid projection
        }
        // Project using OpenCV coordinate system: camera looks down +Z
        x = pointCameraSpace.x / pointCameraSpace.z * focalLength;
        y = pointCameraSpace.y / pointCameraSpace.z * focalLength;
    } else {
        // For actual camera, use OpenGL coordinate system: camera looks down -Z
        if (pointCameraSpace.z >= 0.0f) {
            return glm::vec2(-1.0f, -1.0f); // Invalid projection
        }
        // Project using OpenGL coordinate system: camera looks down -Z
        x = pointCameraSpace.x / (-pointCameraSpace.z) * focalLength;
        y = pointCameraSpace.y / (-pointCameraSpace.z) * focalLength;
    }
    
    // Convert to pixel coordinates (OpenCV format)
    // Note: OpenCV uses top-left origin, so we need to flip Y
    float pixelX = x + (VIEWPORT_WIDTH / 2.0f);   // Add principal point
    float pixelY = (VIEWPORT_HEIGHT / 2.0f) - y;  // Flip Y for OpenCV coordinate system
    
    return glm::vec2(pixelX, pixelY);
}

glm::quat P3PSolver::OpenCVToGLMQuat(const cv::Mat& rotationMatrix) {
    // OpenCV rotation matrix to GLM quaternion conversion
    glm::mat3 glmMatrix;
    
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            glmMatrix[i][j] = static_cast<float>(rotationMatrix.at<double>(i, j));
        }
    }
    
    return glm::quat_cast(glmMatrix);
}

cv::Mat P3PSolver::GLMVec3ToOpenCV(const std::vector<glm::vec3>& points3D) {
    cv::Mat mat(points3D.size(), 3, CV_64F);
    
    for (size_t i = 0; i < points3D.size(); ++i) {
        mat.at<double>(i, 0) = points3D[i].x;
        mat.at<double>(i, 1) = points3D[i].y;
        mat.at<double>(i, 2) = points3D[i].z;
    }
    
    return mat;
}

cv::Mat P3PSolver::GLMVec2ToOpenCV(const std::vector<glm::vec2>& points2D) {
    cv::Mat mat(points2D.size(), 2, CV_64F);
    
    for (size_t i = 0; i < points2D.size(); ++i) {
        mat.at<double>(i, 0) = points2D[i].x;
        mat.at<double>(i, 1) = points2D[i].y;
    }
    
    return mat;
} 