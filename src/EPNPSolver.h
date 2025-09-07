#pragma once

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <vector>
#include <opencv2/core.hpp>
#include <opencv2/calib3d.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include <cmath>
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <ApplicationState.h>

/**
 * @brief P3P (Perspective-n-Point) solver for camera pose estimation
 * 
 * This class provides functionality to solve the camera pose estimation problem
 * using the EPNP (Efficient Perspective-n-Point) algorithm via OpenCV.
 */
class EPNPSolver {
public:
    /**
     * @brief Structure representing a camera pose solution
     */
    struct Solution {
        glm::vec3 position;  ///< Camera position in world coordinates
        glm::quat rotation;  ///< Camera rotation as quaternion
        float error;         ///< Reprojection error of the solution
    };

    /**
     * @brief Solve camera pose using EPNP algorithm
     * 
     * @param points3D Vector of 3D points in world coordinates
     * @param points2D Vector of corresponding 2D points in image coordinates
     * @param fov Camera field of view in radians
     * @return Vector of solutions (typically one solution for EPNP)
     */
    static std::vector<Solution> SolveEPNP(
        const std::vector<glm::vec3>& points3D,
        const std::vector<glm::vec2>& points2D,
        float fov
    );

    /**
     * @brief Project a 3D point to 2D image coordinates
     * 
     * @param point3D 3D point in world coordinates
     * @param cameraPosition Camera position in world coordinates
     * @param cameraRotation Camera rotation as quaternion
     * @param fov Camera field of view in radians
     * @return 2D point in image coordinates
     */
    static glm::vec2 ProjectPoint(
        const glm::vec3& point3D,
        const glm::vec3& cameraPosition,
        const glm::quat& cameraRotation,
        float fov
    );

private:
    /**
     * @brief Compute reprojection error for a camera pose solution
     */
    static float ComputeError(
        const glm::vec3& position,
        const glm::quat& rotation,
        const std::vector<glm::vec3>& points3D,
        const std::vector<glm::vec2>& points2D,
        float fov
    );

    /**
     * @brief Convert OpenCV rotation matrix to GLM quaternion
     */
    static glm::quat OpenCVToGLMQuat(const cv::Mat& rotationMatrix);
    
    /**
     * @brief Convert GLM 3D points to OpenCV matrix format
     */
    static cv::Mat GLMVec3ToOpenCV(const std::vector<glm::vec3>& points3D);
    
    /**
     * @brief Convert GLM 2D points to OpenCV matrix format
     */
    static cv::Mat GLMVec2ToOpenCV(const std::vector<glm::vec2>& points2D);
}; 