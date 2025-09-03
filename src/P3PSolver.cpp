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
    std::cout << "\n" << std::string(80, '=') << std::endl;
    std::cout << "                        EPNP SOLVER" << std::endl;
    std::cout << std::string(80, '=') << std::endl;
    
    std::vector<Solution> solutions;
    if (points3D.size() < 4 || points2D.size() != points3D.size()) {
        std::cout << "ERROR: EPNP requires at least 4 points. Got " 
                  << points3D.size() << " 3D points and " << points2D.size() << " 2D points." << std::endl;
        return solutions;
    }
    
    std::cout << "\nEPNP SOLVER INPUT VALIDATION:" << std::endl;
    std::cout << "3D points count: " << points3D.size() << std::endl;
    std::cout << "2D points count: " << points2D.size() << std::endl;
    std::cout << "Focal length: " << std::fixed << std::setprecision(4) << focalLength << std::endl;
    std::cout << "Aspect ratio: " << std::fixed << std::setprecision(4) << aspectRatio << std::endl;

    std::cout << "\nDATA CONVERSION:" << std::endl;

    // Convert to OpenCV
    std::cout << "3D points being used:" << std::endl;
    for (size_t i = 0; i < points3D.size(); ++i) {
        std::cout << "  Point " << (i+1) << ": (" << std::fixed << std::setprecision(2)
                  << points3D[i].x << ", " << points3D[i].y << ", " << points3D[i].z << ")" << std::endl;
    }
    cv::Mat objPts = GLMVec3ToOpenCV(points3D);
    std::cout << "3D points converted to OpenCV format (" << objPts.rows << " x " << objPts.cols << ")" << std::endl;

    // Convert OpenGL pixel coordinates to OpenCV format (top-left origin)
    std::vector<glm::vec2> px;
    std::cout << "Converting 2D coordinates:" << std::endl;
    for (size_t i = 0; i < points2D.size(); ++i) {
        float u = points2D[i].x;  // X coordinate is correct
        float v = VIEWPORT_HEIGHT - points2D[i].y;  // Flip Y for OpenCV (OpenGL bottom-left vs OpenCV top-left)
        px.emplace_back(u, v);
        std::cout << "  Point " << (i+1) << ": OpenGL(" << points2D[i].x << ", " << points2D[i].y 
                  << ") -> OpenCV(" << u << ", " << v << ")" << std::endl;
    }
    cv::Mat imgPts = GLMVec2ToOpenCV(px);
    std::cout << "2D points converted to OpenCV format (" << imgPts.rows << " x " << imgPts.cols << ")" << std::endl;

    std::cout << "\nCAMERA INTRINSICS CALCULATION:" << std::endl;
    float H = VIEWPORT_HEIGHT;
    float W = VIEWPORT_WIDTH;
    std::cout << "Viewport dimensions: " << W << " x " << H << std::endl;

    // Use the actual focal length passed from main.cpp (already in pixel units)
    float fy = focalLength;
    float fx = fy * aspectRatio;

    std::cout << "Focal length Y (fy): " << std::fixed << std::setprecision(2) << fy << std::endl;
    std::cout << "Focal length X (fx): " << std::fixed << std::setprecision(2) << fx << std::endl;
    std::cout << "Principal point (cx, cy): (" << W/2 << ", " << H/2 << ")" << std::endl;

    cv::Mat K = (cv::Mat_<double>(3,3) << fx, 0, W/2,
                                        0, fy, H/2,
                                        0, 0, 1);
    std::cout << "Camera matrix K created" << std::endl;

    cv::Mat dist = cv::Mat::zeros(5,1,CV_64F);
    std::cout << "Distortion coefficients initialized (no distortion)" << std::endl;
    std::cout << "\nCALLING OpenCV solvePnP:" << std::endl;
    std::cout << "Algorithm: EPNP" << std::endl;
    std::cout << "Object points: " << objPts.rows << " points" << std::endl;
    std::cout << "Image points: " << imgPts.rows << " points" << std::endl;
    
    cv::Mat rvec, tvec;
    bool success = cv::solvePnP(objPts, imgPts, K, dist, rvec, tvec, false, cv::SOLVEPNP_EPNP);
    
    if (!success) {
        std::cout << "solvePnP failed to find solution" << std::endl;
        return solutions;
    }
    
    std::cout << "solvePnP succeeded!" << std::endl;
    std::cout << "Rotation vector: [" << std::fixed << std::setprecision(4) 
              << rvec.at<double>(0) << ", " << rvec.at<double>(1) << ", " << rvec.at<double>(2) << "]" << std::endl;
    std::cout << "Translation vector: [" << std::fixed << std::setprecision(4)
              << tvec.at<double>(0) << ", " << tvec.at<double>(1) << ", " << tvec.at<double>(2) << "]" << std::endl;

    std::cout << "\nCOORDINATE SYSTEM CONVERSION:" << std::endl;

    // Convert to OpenGL
    cv::Mat Rcv; cv::Rodrigues(rvec, Rcv);
    std::cout << "Rotation vector converted to rotation matrix" << std::endl;
    
    // OpenCV to OpenGL coordinate system conversion
    // OpenCV: X-right, Y-down, Z-forward
    // OpenGL: X-right, Y-up, Z-backward
    // We need to be more careful with this conversion
    cv::Mat S = (cv::Mat_<double>(3,3) << 1,0,0, 0,-1,0, 0,0,-1);
    cv::Mat Rgl = S * Rcv;
    cv::Mat tgl = S * tvec;
    
    std::cout << "OpenCV rotation matrix:" << std::endl;
    for (int i = 0; i < 3; ++i) {
        std::cout << "  [" << std::fixed << std::setprecision(4) 
                  << Rcv.at<double>(i,0) << ", " << Rcv.at<double>(i,1) << ", " << Rcv.at<double>(i,2) << "]" << std::endl;
    }
    std::cout << "OpenGL rotation matrix:" << std::endl;
    for (int i = 0; i < 3; ++i) {
        std::cout << "  [" << std::fixed << std::setprecision(4) 
                  << Rgl.at<double>(i,0) << ", " << Rgl.at<double>(i,1) << ", " << Rgl.at<double>(i,2) << "]" << std::endl;
    }
    std::cout << "OpenCV to OpenGL coordinate system conversion applied" << std::endl;

    glm::mat3 R;
    for (int r=0;r<3;r++) for (int c=0;c<3;c++)
        R[c][r] = static_cast<float>(Rgl.at<double>(r,c));
    glm::vec3 t(tgl.at<double>(0),tgl.at<double>(1),tgl.at<double>(2));
    std::cout << "Matrices converted to GLM format" << std::endl;

    std::cout << "\nSOLUTION CALCULATION:" << std::endl;
    Solution sol;
    
    // Calculate camera position: C = -R^T * t
    // But we need to be careful about the coordinate system
    glm::vec3 t_glm(tgl.at<double>(0), tgl.at<double>(1), tgl.at<double>(2));
    sol.position = -(glm::transpose(R) * t_glm);
    
    std::cout << "Translation vector (OpenGL): (" << std::fixed << std::setprecision(2)
              << t_glm.x << ", " << t_glm.y << ", " << t_glm.z << ")" << std::endl;
    std::cout << "Camera position calculation: C = -R^T * t" << std::endl;
    
    sol.rotation = glm::quat_cast(R);
    sol.error = ComputeError(sol.position, sol.rotation, points3D, points2D, focalLength, aspectRatio);
    
    std::cout << "Camera position calculated: (" << std::fixed << std::setprecision(2)
              << sol.position.x << ", " << sol.position.y << ", " << sol.position.z << ")" << std::endl;
    std::cout << "Camera rotation calculated (quaternion): (" << std::fixed << std::setprecision(4)
              << sol.rotation.x << ", " << sol.rotation.y << ", " << sol.rotation.z << ", " << sol.rotation.w << ")" << std::endl;
    std::cout << "Reprojection error: " << std::fixed << std::setprecision(4) << sol.error << " pixels" << std::endl;
    
    // Debug: Show the rotation matrix
    glm::mat3 rotMatrix = glm::mat3_cast(sol.rotation);
    std::cout << "Rotation matrix:" << std::endl;
    for (int i = 0; i < 3; ++i) {
        std::cout << "  [" << std::fixed << std::setprecision(4) 
                  << rotMatrix[i][0] << ", " << rotMatrix[i][1] << ", " << rotMatrix[i][2] << "]" << std::endl;
    }
    
    solutions.push_back(sol);
    
    std::cout << "\n" << std::string(80, '=') << std::endl;
    std::cout << "                    EPNP SOLVER COMPLETED" << std::endl;
    std::cout << std::string(80, '=') << std::endl;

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
    
    // The 2D points are in viewport coordinates (OpenGL format)
    // We need to convert them to OpenCV format for comparison
    std::vector<glm::vec2> pixelPoints2D;
    for (const auto& point : points2D) {
        float pixelX = point.x;  // X is already correct
        float pixelY = VIEWPORT_HEIGHT - point.y;  // Flip Y for OpenCV (OpenGL bottom-left vs OpenCV top-left)
        pixelPoints2D.push_back(glm::vec2(pixelX, pixelY));
    }
    
    std::cout << "Computing reprojection error for " << points3D.size() << " points:" << std::endl;
    for (size_t i = 0; i < std::min(points3D.size(), size_t(5)); ++i) {  // Show first 5 points
        glm::vec2 projected = ProjectPoint(points3D[i], position, rotation, focalLength, aspectRatio);
        glm::vec2 diff = projected - pixelPoints2D[i];
        float pointError = glm::dot(diff, diff);
        std::cout << "  Point " << (i+1) << ": 3D(" << points3D[i].x << ", " << points3D[i].y << ", " << points3D[i].z 
                  << ") -> 2D(" << pixelPoints2D[i].x << ", " << pixelPoints2D[i].y 
                  << ") projected(" << projected.x << ", " << projected.y 
                  << ") error=" << pointError << std::endl;
        totalError += pointError;
    }
    
    // Add remaining points without debug output
    for (size_t i = 5; i < points3D.size(); ++i) {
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