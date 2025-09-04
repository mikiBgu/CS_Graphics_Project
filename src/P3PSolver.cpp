#include "P3PSolver.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include <cmath>
#include <algorithm>
#include <iostream>
#include <iomanip>

// Hardcoded screen dimensions for the right viewport
constexpr float VIEWPORT_WIDTH = 640.0f;  // Half of 1280
constexpr float VIEWPORT_HEIGHT = 720.0f;



std::vector<P3PSolver::Solution> P3PSolver::SolveEPNP(
    const std::vector<glm::vec3>& points3D,
    const std::vector<glm::vec2>& points2D,
    float fov
) {
    
    std::vector<Solution> solutions;

    if (points3D.size() < 4 || points2D.size() != points3D.size()) {
        std::cout << "ERROR: EPNP requires at least 4 points. Got " 
                  << points3D.size() << " 3D points and " << points2D.size() << " 2D points." << std::endl;
        return solutions;
    }
    
    cv::Mat objPts = GLMVec3ToOpenCV(points3D);

    // Convert OpenGL pixel coordinates to OpenCV format (top-left origin)
    std::vector<glm::vec2> px;
    for (size_t i = 0; i < points2D.size(); ++i) {
        float u = points2D[i].x;  // X coordinate is correct
        float v = VIEWPORT_HEIGHT - points2D[i].y;  // Flip Y for OpenCV (OpenGL bottom-left vs OpenCV top-left)
        px.emplace_back(u, v);
    }

    cv::Mat imgPts = GLMVec2ToOpenCV(px);

    float fy = (VIEWPORT_HEIGHT/(2.0f * tan(fov / 2.0f)));
    float fx = fy;

    cv::Mat K = (cv::Mat_<double>(3,3) << fx, 0, (VIEWPORT_WIDTH - 1)/2,
                                        0, fy, (VIEWPORT_HEIGHT - 1)/2,
                                        0, 0, 1);


    cv::Mat dist = cv::Mat::zeros(5,1,CV_64F);
    
    cv::Mat rvec, tvec;
    bool success = cv::solvePnP(objPts, imgPts, K, dist, rvec, tvec, false, cv::SOLVEPNP_EPNP);
    
    if (!success) {
        std::cout << "solvePnP failed to find solution" << std::endl;
        return solutions;
    }
    

    // Convert to OpenGL
    cv::Mat Rcv; cv::Rodrigues(rvec, Rcv);
    
    cv::Mat S = (cv::Mat_<double>(3,3) << 1,0,0, 0,-1,0, 0,0,-1);
    cv::Mat Rgl = S * Rcv;
    cv::Mat tgl = S * tvec;
    

    glm::mat3 R;
    for (int r=0;r<3;r++) for (int c=0;c<3;c++)
        R[c][r] = static_cast<float>(Rgl.at<double>(r,c));
    glm::vec3 t(tgl.at<double>(0),tgl.at<double>(1),tgl.at<double>(2));

    Solution sol;
    
    // Calculate camera position: C = -R^T * t
    // For OpenCV to OpenGL conversion, we need to use the original OpenCV translation
    // and apply the coordinate system conversion properly
    glm::vec3 t_glm(tgl.at<double>(0), tgl.at<double>(1), tgl.at<double>(2));
    
    // Try different position calculation methods
    glm::vec3 pos = -(glm::transpose(R) * t_glm);  // Current method
    
    
    // Use method 1 for now (we'll determine the best one based on results)
    sol.position = pos;
    
    sol.rotation = glm::quat_cast(R);
    sol.error = ComputeError(sol.position, sol.rotation, points3D, points2D, fov);
    
    solutions.push_back(sol);


    return solutions;
}

float P3PSolver::ComputeError(
    const glm::vec3& position,
    const glm::quat& rotation,
    const std::vector<glm::vec3>& points3D, 
    const std::vector<glm::vec2>& points2D,
    float fov
) {
    float totalError = 0.0f;
    
    // The 2D points are in viewport coordinates (OpenGL format)
    // We need to convert them to OpenCV format for comparison
    std::vector<glm::vec2> pixelPoints2D;
    for (const auto& point : points2D) {
        float pixelX = point.x;  // X is already correct
        float pixelY = VIEWPORT_HEIGHT - point.y;  // Flip Y for OpenCV (OpenGL bottom-left vs OpenCV top-left)
        pixelPoints2D.push_back(glm::vec2(pixelX, pixelY));
    }
    
    for (size_t i = 0; i < std::min(points3D.size(), size_t(5)); ++i) {  // Show first 5 points
        glm::vec2 projected = ProjectPoint(points3D[i], position, rotation, fov);
        glm::vec2 diff = projected - pixelPoints2D[i];
        float pointError = glm::dot(diff, diff);
        totalError += pointError;
    }
    
    // Add remaining points without debug output
    for (size_t i = 5; i < points3D.size(); ++i) {
        glm::vec2 projected = ProjectPoint(points3D[i], position, rotation, fov);
        glm::vec2 diff = projected - pixelPoints2D[i];
        totalError += glm::dot(diff, diff);
    }
    
    return totalError / points3D.size();
}

glm::vec2 P3PSolver::ProjectPoint(
    const glm::vec3& point3D,
    const glm::vec3& cameraPosition,
    const glm::quat& cameraRotation,
    float fov
) {

    float focalLength = (VIEWPORT_HEIGHT/(2.0f * tan(fov / 2.0f)));


    // Transform point to camera space
    glm::vec3 pointCameraSpace = glm::rotate(cameraRotation, point3D - cameraPosition);
    
    // The EPNP solution is already in OpenGL coordinate system after conversion
    // We should always use OpenGL coordinate system for projection
    // Check if point is behind camera (OpenGL: camera looks down -Z)
        if (pointCameraSpace.z >= 0.0f) {
        return glm::vec2(-1.0f, -1.0f); // Invalid projection - point behind camera
    }
    
    // Project using OpenGL coordinate system: camera looks down -Z
    float x = pointCameraSpace.x / (-pointCameraSpace.z) * focalLength;
    float y = pointCameraSpace.y / (-pointCameraSpace.z) * focalLength;
    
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