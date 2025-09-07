#pragma once

#include <opencv2/core.hpp>
#include <glm/glm.hpp>
#include "Shader.h"
#include "Dem.h"
#include "P3PSolver.h"

class Feature2DManager {
public:
    // Main feature matching operations
    static void toggle();
    static void clearDatabase();
    static void indexCurrentView(Shader& shader, const Dem& terrain);
    static void matchAndSolve(Shader& shader, const Dem& terrain);
    static void generateAutomaticDataset(Shader& shader, const Dem& terrain);
    
    // Utility functions
    static cv::Mat captureRightViewportBGR();
    static glm::vec3 readWorldPosFromPicking(int u, int vBottomLeft);
    
private:
    static void buildCameraFromSolutionAndPush(const P3PSolver::Solution& solution);
};
