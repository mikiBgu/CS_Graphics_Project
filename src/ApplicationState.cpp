#include "ApplicationState.h"
#include "Camera.h"  // Now include Camera.h in the implementation file

// ============================================================================
// GLOBAL APPLICATION STATE
// ============================================================================

// Global application state instance
ApplicationState g_appState;

// Global SIFT detector (shared between indexing and matching functions)
cv::Ptr<cv::SIFT> g_siftDetector = cv::SIFT::create(2000);

// Global FLANN matcher for floating-point descriptors (SIFT)
cv::Ptr<cv::DescriptorMatcher> g_flannMatcher = cv::DescriptorMatcher::create(cv::DescriptorMatcher::FLANNBASED);
