#include "Feature2DManager.h"
#include "ApplicationState.h"
#include "P3PSolver.h"
#include "Renderer.h"
#include <iostream>
#include <opencv2/imgproc.hpp>
#include <opencv2/features2d.hpp>
#include <opencv2/calib3d.hpp>
#include <glm/gtc/matrix_transform.hpp>

// External global variables (defined in ApplicationState.cpp)
extern cv::Ptr<cv::SIFT> g_siftDetector;
extern cv::Ptr<cv::DescriptorMatcher> g_flannMatcher;

void Feature2DManager::toggle() {
    g_appState.feature2d.enabled = !g_appState.feature2d.enabled;
    std::cout << (g_appState.feature2d.enabled ? "[Feature2D] Enabled" : "[Feature2D] Disabled") << std::endl;
}

void Feature2DManager::clearDatabase() {
    g_appState.feature2d.db.clear();
    std::cout << "[Feature2D] Cleared database" << std::endl;
}

cv::Mat Feature2DManager::captureRightViewportBGR() {
    // Read the right half of the default framebuffer into a BGR cv::Mat (top-left origin)
    int x = static_cast<int>(Constants::SCREEN_WIDTH / 2);
    int y = 0;
    int w = static_cast<int>(Constants::SCREEN_WIDTH / 2);
    int h = static_cast<int>(Constants::SCREEN_HEIGHT);

    std::vector<unsigned char> buffer(static_cast<size_t>(w) * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(x, y, w, h, GL_RGB, GL_UNSIGNED_BYTE, buffer.data());

    cv::Mat rgb(h, w, CV_8UC3, buffer.data());
    cv::Mat bgr;
    cv::cvtColor(rgb, bgr, cv::COLOR_RGB2BGR);
    cv::flip(bgr, bgr, 0); // OpenGL origin bottom-left -> OpenCV top-left
    return bgr.clone();     // own its data
}

glm::vec3 Feature2DManager::readWorldPosFromPicking(int u, int vBottomLeft) {
    // Note: picking FBO is rendered with viewport size (SCREEN_WIDTH/2 x SCREEN_HEIGHT)
    // and origin (0,0) at bottom-left of the right viewport (same coordinates we use).
    glBindFramebuffer(GL_READ_FRAMEBUFFER, g_appState.pickingFBO);
    float px[4] = {0,0,0,0};
    glReadPixels(u, vBottomLeft, 1, 1, GL_RGBA, GL_FLOAT, px);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);

    // Decode world position from color (your mouse picking uses this exact mapping)
    return glm::vec3(
        px[0] * 2000.0f - 1000.0f,
        px[1] * 2000.0f - 1000.0f,
        px[2] * 2000.0f - 1000.0f
    );
}

void Feature2DManager::buildCameraFromSolutionAndPush(const P3PSolver::Solution& solution) {
    // Same recipe as calculateCameraPose() creates a Camera from pose (position + quaternion)
    Camera cam(Constants::DEFAULT_VIEW_POSITION, Constants::DEFAULT_UP_VECTOR,
               Constants::DEFAULT_YAW, Constants::DEFAULT_PITCH);
    cam.m_Position = solution.position;

    glm::mat4 R = glm::mat4_cast(solution.rotation);
    cam.m_Orientation = glm::normalize(glm::vec3(-R[0][2], -R[1][2], -R[2][2]));
    cam.pitch = glm::degrees(asinf(cam.m_Orientation.y));
    float cp = cosf(glm::radians(cam.pitch));
    cam.yaw = (cp > 0.001f) ? glm::degrees(atan2f(cam.m_Orientation.z, cam.m_Orientation.x)) : 0.0f;
    cam.UpdateView();

    g_appState.calculated_cameras.push_back(cam);
    g_appState.currentCalculatedIndex = g_appState.calculated_cameras.size() - 1;
}

void Feature2DManager::indexCurrentView(Shader& /*shader*/, const Dem& /*terrain*/) {
    //std::cout << "[Feature2D] Starting indexing process..." << std::endl;
    
    // 1) Capture right viewport
    cv::Mat img = captureRightViewportBGR();
    //std::cout << "[Feature2D] Captured image: " << img.cols << "x" << img.rows << std::endl;

    // 2) Detect and describe features using global SIFT detector
    FeatureKeyframe kf;
    g_siftDetector->detectAndCompute(img, cv::noArray(), kf.keypoints, kf.descriptors);
    //std::cout << "[Feature2D] Detected " << kf.keypoints.size() << " keypoints" << std::endl;
    
    // Previous ORB implementation (binary descriptors)
    // static cv::Ptr<cv::ORB> orb = cv::ORB::create(2000);
    // FeatureKeyframe kf;
    // orb->detectAndCompute(img, cv::noArray(), kf.keypoints, kf.descriptors);

    if (kf.keypoints.size() < 8 || kf.descriptors.empty()) {
        //std::cout << "[Feature2D] Not enough features to index (" << kf.keypoints.size() << ")" << std::endl;
        return;
    }

    // 3) Map each keypoint to 3D using the picking FBO (per PDF: map features to 3D via picking).
    kf.keypointWorld.resize(kf.keypoints.size(), glm::vec3(0));
    for (size_t i = 0; i < kf.keypoints.size(); ++i) {
        int u = static_cast<int>(std::round(kf.keypoints[i].pt.x));                   // [0..SCREEN_WIDTH/2)
        int vTop = static_cast<int>(std::round(kf.keypoints[i].pt.y));                // OpenCV top-left origin
        int vBottomLeft = static_cast<int>(Constants::SCREEN_HEIGHT) - vTop;          // convert to picking coords
        if (u >= 0 && u < static_cast<int>(Constants::SCREEN_WIDTH/2) &&
            vBottomLeft >= 0 && vBottomLeft < static_cast<int>(Constants::SCREEN_HEIGHT)) {
            kf.keypointWorld[i] = readWorldPosFromPicking(u, vBottomLeft);
        }
    }

    g_appState.feature2d.db.push_back(std::move(kf));
    //std::cout << "[Feature2D] Indexed view #" << g_appState.feature2d.db.size()
              //<< " (features=" << g_appState.feature2d.db.back().keypoints.size() << ")" << std::endl;
}

void Feature2DManager::matchAndSolve(Shader& /*shader*/, const Dem& /*terrain*/) {
    if (g_appState.feature2d.db.empty()) {
        std::cout << "[Feature2D] No reference views indexed. Press 'I' first." << std::endl;
        return;
    }

    // A) Detect on current view using global SIFT detector
    cv::Mat img = captureRightViewportBGR();
    std::vector<cv::KeyPoint> qKpts;
    cv::Mat qDesc;
    g_siftDetector->detectAndCompute(img, cv::noArray(), qKpts, qDesc);
    
    // Previous ORB implementation (binary descriptors) with BruteForce matcher
    // static cv::Ptr<cv::ORB> orb = cv::ORB::create(2000);
    // std::vector<cv::KeyPoint> qKpts;
    // cv::Mat qDesc;
    // orb->detectAndCompute(img, cv::noArray(), qKpts, qDesc);
    
    if (qKpts.size() < 8 || qDesc.empty()) {
        std::cout << "[Feature2D] Not enough features in current view (" << qKpts.size() << ")" << std::endl;
        return;
    }

    // B) For each reference keyframe: FLANN+ratio -> RANSAC inliers -> build 3D-2D and evaluate
    // Using global FLANN matcher for SIFT floating-point descriptors
    std::cout << "[Feature2D] Using FLANN matcher for floating-point descriptors" << std::endl;
    size_t bestRef = SIZE_MAX;
    std::vector<glm::vec3> bestPts3D;
    std::vector<glm::vec2> bestPts2D;
    float bestError = std::numeric_limits<float>::infinity();
    P3PSolver::Solution bestSol{};

    for (size_t r = 0; r < g_appState.feature2d.db.size(); ++r) {
        const FeatureKeyframe& ref = g_appState.feature2d.db[r];
        if (ref.descriptors.empty()) continue;

        // knn + ratio test using global FLANN matcher
        std::vector<std::vector<cv::DMatch>> knn;
        g_flannMatcher->knnMatch(qDesc, ref.descriptors, knn, 2);
        std::vector<cv::DMatch> good;
        for (auto& pair : knn) {
            if (pair.size() == 2 && pair[0].distance < 0.75f * pair[1].distance) good.push_back(pair[0]);
        }
        if (good.size() < 8) continue;

        // RANSAC (2D-2D) to cull outliers
        std::vector<cv::Point2f> qPts, rPts;
        qPts.reserve(good.size()); rPts.reserve(good.size());
        for (auto& m : good) {
            qPts.emplace_back(qKpts[m.queryIdx].pt);
            rPts.emplace_back(ref.keypoints[m.trainIdx].pt);
        }
        cv::Mat inlierMask;
        if (qPts.size() >= 8) {
            cv::findFundamentalMat(qPts, rPts, cv::FM_RANSAC, 3.0, 0.99, inlierMask);
        } else {
            inlierMask = cv::Mat::ones((int)qPts.size(), 1, CV_8U);
        }

        // Build 3D-2D correspondences (use only inliers)
        std::vector<glm::vec3> pts3D;
        std::vector<glm::vec2> pts2D;   // viewport coords bottom-left origin
        for (int i = 0; i < (int)good.size(); ++i) {
            if (!inlierMask.empty() && !inlierMask.at<uchar>(i)) continue;
            const auto& m = good[i];

            // 3D from reference
            glm::vec3 P = ref.keypointWorld[m.trainIdx];
            if (!std::isfinite(P.x) || !std::isfinite(P.y) || !std::isfinite(P.z)) continue;

            // 2D from current (convert OpenCV top-left to viewport bottom-left)
            float u = qKpts[m.queryIdx].pt.x;
            float v = static_cast<float>(Constants::SCREEN_HEIGHT) - qKpts[m.queryIdx].pt.y;

            // validate within viewport bounds (half width)
            if (u < 0 || u >= (float)(Constants::SCREEN_WIDTH/2) || v < 0 || v >= (float)Constants::SCREEN_HEIGHT) continue;

            pts3D.push_back(P);
            pts2D.emplace_back(u, v);
        }

        if (pts3D.size() < 4) continue;

        // EPnP (same intrinsics convention as your solver: viewport width=640, height=720)
        float fovRadians = glm::radians(g_appState.camera_view.Zoom);
        auto sols = P3PSolver::SolveEPNP(pts3D, pts2D, fovRadians);
        if (sols.empty()) continue;

        // pick first (your solver returns one) and use its reprojection error
        const auto& sol = sols[0];
        if (sol.error < bestError) {
            bestError = sol.error;
            bestRef = r;
            bestPts3D = std::move(pts3D);
            bestPts2D = std::move(pts2D);
            bestSol = sol;
        }
    }

        // after we've found bestRef / bestSol
        if (bestRef == SIZE_MAX) {
            std::cout << "[Feature2D] No viable matches/inliers found." << std::endl;
            return;
        }

        // --- NEW: quality gate ---
        const int   MIN_INLIERS = 30;        // tune: 20–40 is typical
        const float MAX_MSE     = 3000.0f;   // mean squared px error (since ComputeError returns MSE)
        if ((int)bestPts3D.size() < MIN_INLIERS || bestError > MAX_MSE) {
            std::cout << "[Feature2D] Rejected pose (inliers=" << bestPts3D.size()
                    << ", mse=" << bestError << ")" << std::endl;
            return;
        }

        buildCameraFromSolutionAndPush(bestSol);
        float rms = std::sqrt(bestError);
        std::cout << "[Feature2D] Pose from features added (ref #" << (bestRef+1)
                << ", inliers=" << bestPts3D.size()
                << ", rmsErr=" << rms << " px)" << std::endl;
}

void Feature2DManager::generateAutomaticDataset(Shader& shader, const Dem& terrain) {
    std::cout << "[AutoDataset] Starting comprehensive dataset generation..." << std::endl;
    
    // Clear existing database first
    clearDatabase();
    
    // Save current camera state
    Camera originalCamera = g_appState.camera_view;
    
    // Grid traversal parameters
    const float TERRAIN_MIN = -1024.0f;    // Terrain bounds
    const float TERRAIN_MAX = 1024.0f;
    const float XZ_STEP = 200.0f;          // Step size for X and Z (every 200 units)
    const float Y_MIN = 200.0f;            // Minimum height
    const float Y_MAX = 1000.0f;           // Maximum height  
    const float Y_STEP = 200.0f;           // Height step (every 200 units)
    
    // Calculate total number of positions for progress reporting
    int xSteps = static_cast<int>((TERRAIN_MAX - TERRAIN_MIN) / XZ_STEP) + 1;
    int zSteps = static_cast<int>((TERRAIN_MAX - TERRAIN_MIN) / XZ_STEP) + 1;
    int ySteps = static_cast<int>((Y_MAX - Y_MIN) / Y_STEP) + 1;
    int totalPositions = xSteps * zSteps * ySteps;
    int currentPosition = 0;
    
    std::cout << "[AutoDataset] Will generate " << totalPositions << " views across " 
              << xSteps << "x" << zSteps << " grid at " << ySteps << " height levels" << std::endl;
    
    // Traverse the grid
    for (float y = Y_MIN; y <= Y_MAX; y += Y_STEP) {
        for (float x = TERRAIN_MIN; x <= TERRAIN_MAX; x += XZ_STEP) {
            for (float z = TERRAIN_MIN; z <= TERRAIN_MAX; z += XZ_STEP) {
                currentPosition++;
                
                // Progress reporting every 10 positions
                if (currentPosition % 10 == 0 || currentPosition == totalPositions) {
                    std::cout << "[AutoDataset] Progress: " << currentPosition << "/" << totalPositions 
                              << " (" << (currentPosition * 100 / totalPositions) << "%)" << std::endl;
                }
                
                // Set camera position
                g_appState.camera_view.m_Position = glm::vec3(x, y, z);
                
                // Generate multiple orientations at each position for better coverage
                float yawAngles[] = {0.0f, 90.0f, 180.0f, 270.0f};  // 4 cardinal directions
                float pitchAngles[] = {-30.0f, -10.0f, 10.0f};      // 3 pitch angles
                
                for (float yaw : yawAngles) {
                    for (float pitch : pitchAngles) {
                        // Set camera orientation
                        g_appState.camera_view.yaw = yaw;
                        g_appState.camera_view.pitch = pitch;
                        g_appState.camera_view.UpdateView();
                        
                        // Force a render to update the framebuffer
                        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
                        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                        
                        // Render right viewport (this is what gets captured)
                        glViewport(Constants::SCREEN_WIDTH / 2, 0, Constants::SCREEN_WIDTH / 2, Constants::SCREEN_HEIGHT);
                        shader.Bind();
                        
                        glm::mat4 projR = glm::perspective(
                            glm::radians(g_appState.camera_view.Zoom), 
                            Constants::VIEWPORT_ASPECT_RATIO, 
                            Constants::CAMERA_NEAR_PLANE, 
                            Constants::CAMERA_FAR_PLANE
                        );
                        glm::mat4 viewR = g_appState.camera_view.GetViewMatrix();
                        shader.SetUniformMat4f("u_MVP", projR * viewR);
                        shader.SetUniform1i("mode", 0);  // Normal terrain mode
                        terrain.Draw(shader);
                        
                        // Render color picking pass (needed for 3D mapping)
                        Renderer::renderColorPickingPass(shader, terrain);
                        
                        // Index this view (same as pressing 'I')
                        indexCurrentView(shader, terrain);
                        
                        // Small delay to ensure rendering is complete
                        glFinish();
                    }
                }
            }
        }
    }
    
    // Restore original camera state
    g_appState.camera_view = originalCamera;
    
    std::cout << "[AutoDataset] Comprehensive dataset generation complete!" << std::endl;
    std::cout << "[AutoDataset] Generated " << g_appState.feature2d.db.size() << " reference views from " 
              << totalPositions << " positions with multiple orientations." << std::endl;
    std::cout << "[AutoDataset] You can now move around and press 'B' while recording to test feature matching." << std::endl;
}
