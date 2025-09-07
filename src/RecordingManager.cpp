#include "RecordingManager.h"
#include "ApplicationState.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>

void RecordingManager::toggleRecording() {
    g_appState.recording = !g_appState.recording;
    if (g_appState.recording) {
        g_appState.flightPath.clear();
        g_appState.cameraPositions.clear();
        std::cout << "Recording started" << std::endl;
    } else {
        std::cout << "Recording stopped" << std::endl;
    }
}

void RecordingManager::togglePlaybackMode() {
    g_appState.playbackMode = !g_appState.playbackMode;
    if (g_appState.playbackMode) {
        g_appState.recording = false; // Disable recording when entering playback
        std::cout << "Playback mode enabled" << std::endl;
    } else {
        std::cout << "Playback mode disabled" << std::endl;
    }
}

void RecordingManager::addCameraPosition() {
    // Add to path for visualization
    g_appState.flightPath.push_back({
        g_appState.camera_view.m_Position, 
        glm::quat_cast(g_appState.camera_view.GetViewMatrix())
    });
    
    // Add to camera positions for playback
    CameraPosition newPos;
    newPos.position = g_appState.camera_view.m_Position;
    newPos.orientation = g_appState.camera_view.m_Orientation;
    newPos.yaw = g_appState.camera_view.yaw;
    newPos.pitch = g_appState.camera_view.pitch;
    g_appState.cameraPositions.push_back(newPos);
    
    g_appState.currentPositionIndex = g_appState.cameraPositions.size() - 1;
    std::cout << "Added camera position " << g_appState.currentPositionIndex + 1 << std::endl;
}

void RecordingManager::navigateRecordedPositions(int direction) {
    if (g_appState.cameraPositions.empty()) return;
    
    if (direction > 0 && g_appState.currentPositionIndex < g_appState.cameraPositions.size() - 1) {
        g_appState.currentPositionIndex++;
    } else if (direction < 0 && g_appState.currentPositionIndex > 0) {
        g_appState.currentPositionIndex--;
    } else {
        return; // No change needed
    }
    
    // Update camera to selected position
    const CameraPosition& pos = g_appState.cameraPositions[g_appState.currentPositionIndex];
    g_appState.camera_view.m_Position = pos.position;
    g_appState.camera_view.m_Orientation = pos.orientation;
    g_appState.camera_view.yaw = pos.yaw;
    g_appState.camera_view.pitch = pos.pitch;
    g_appState.camera_view.UpdateView();
    
    std::cout << "Navigated to position " << g_appState.currentPositionIndex + 1 << " of " << g_appState.cameraPositions.size() << std::endl;
}

void RecordingManager::updateRecording() {
    // Record flight path if recording is enabled
    if (g_appState.recording) {
        g_appState.flightPath.push_back({
            g_appState.camera_view.m_Position, 
            glm::quat_cast(g_appState.camera_view.GetViewMatrix())
        });
    }
}
