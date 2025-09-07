#pragma once
#include "ApplicationState.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>

class RecordingManager {
public:
    // Recording and playback control
    static void toggleRecording();
    static void togglePlaybackMode();
    
    // Position management
    static void addCameraPosition();
    static void navigateRecordedPositions(int direction);
    
    // Recording update (called each frame)
    static void updateRecording();
};
