#pragma once

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <vector>
#include <opencv2/core.hpp>
#include <opencv2/calib3d.hpp>

class P3PSolver {
public:
    struct Solution {
        glm::vec3 position;
        glm::quat rotation;
        float error;
    };

    // Solve P3P problem given 3D points and their 2D projections
    static std::vector<Solution> Solve(
        const std::vector<glm::vec3>& points3D,
        const std::vector<glm::vec2>& points2D,
        float focalLength,
        float aspectRatio
    );

    // New EPNP solver that can handle more points
    static std::vector<Solution> SolveEPNP(
        const std::vector<glm::vec3>& points3D,
        const std::vector<glm::vec2>& points2D,
        float focalLength,
        float aspectRatio
    );

    // Make ProjectPoint public so it can be used for validation
    static glm::vec2 ProjectPoint(
        const glm::vec3& point3D,
        const glm::vec3& cameraPosition,
        const glm::quat& cameraRotation,
        float focalLength,
        float aspectRatio
    );

private:
    // Helper functions for P3P solution
    static float ComputeError(
        const glm::vec3& position,
        const glm::quat& rotation,
        const std::vector<glm::vec3>& points3D,
        const std::vector<glm::vec2>& points2D,
        float focalLength,
        float aspectRatio
    );

    // Helper function to convert OpenCV rotation matrix to GLM quaternion
    static glm::quat OpenCVToGLMQuat(const cv::Mat& rotationMatrix);
    
    // Helper function to convert GLM vectors to OpenCV format
    static cv::Mat GLMVec3ToOpenCV(const std::vector<glm::vec3>& points3D);
    static cv::Mat GLMVec2ToOpenCV(const std::vector<glm::vec2>& points2D);
}; 