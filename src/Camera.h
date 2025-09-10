#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <GLFW/glfw3.h>
#include "Constants.h"

// Camera movement directions
enum Camera_Movement {
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT
};

class Camera
{
public:
    // Camera Attributes
    glm::vec3 m_Position;
    glm::vec3 m_Orientation;
    glm::vec3 m_Up;
    
    // Euler Angles
    float yaw;
    float pitch;
    
    // Camera options
    float m_KeySensitivity;
    float m_MouseSensitivity;
    float m_ScrollSensitivity;
    float Zoom;
    
    // Screen dimensions
    int m_Width;
    int m_Height;
    
    // Projection parameters
    float m_FOVdegree;
    float m_Aspect;
    float m_Near;
    float m_Far;
    float m_Left, m_Right, m_Bottom, m_Top;
    
    // Time handling
    // float deltaTime;
    // float lastFrame;
    
    // Mouse position
    float m_OldMouseX;
    float m_OldMouseY;
    float m_NewMouseX;
    float m_NewMouseY;
    //bool isFirstTime;
    
    // Matrices
    glm::mat4 m_Projection;
    glm::mat4 m_View;
    
    // Constructor with vectors
    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f), 
           glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f),
           float initialYaw = -90.0f, 
           float initialPitch = 0.0f) 
        : m_Position(position), m_Up(up), yaw(initialYaw), pitch(initialPitch),
          m_KeySensitivity(2.5f * 100.0f), m_MouseSensitivity(0.1f), m_ScrollSensitivity(2.0f), Zoom(45.0f),
          m_Width(Constants::SCREEN_WIDTH/2), m_Height(Constants::SCREEN_HEIGHT)
    {
        // Initialize orientation vector
        glm::vec3 front;
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        m_Orientation = glm::normalize(front);
        
        // Initialize view and projection matrices
        m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
        m_Projection = glm::perspective(glm::radians(Zoom), (float)m_Width / (float)m_Height, 0.1f, 100.0f);
    }
    
    // Constructor with scalar values
    Camera(int width, int height, 
           float posX = 0.0f, float posY = 0.0f, float posZ = 0.0f,
           float upX = 0.0f, float upY = 1.0f, float upZ = 0.0f,
           float initialYaw = -90.0f, float initialPitch = 0.0f)
        : m_Position(glm::vec3(posX, posY, posZ)), m_Up(glm::vec3(upX, upY, upZ)),
          yaw(initialYaw), pitch(initialPitch),
          m_KeySensitivity(2.5f * 100.0f), m_MouseSensitivity(0.1f), m_ScrollSensitivity(2.0f), Zoom(45.0f),
          m_Width(width), m_Height(height)
    {
        // Initialize orientation vector
        glm::vec3 front;
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        m_Orientation = glm::normalize(front);
        
        // Initialize view and projection matrices
        m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
        m_Projection = glm::perspective(glm::radians(Zoom), (float)m_Width / (float)m_Height, 0.1f, 100.0f);
    }
    
    // Returns the view matrix calculated using Euler Angles and the LookAt Matrix
    glm::mat4 GetViewMatrix() const;
    
    // Returns the projection matrix
    glm::mat4 GetProjectionMatrix() const;
    
    // Processes input received from any keyboard-like input system
    void ProcessKeyboard(Camera_Movement direction, float deltaTime, bool shiftPressed);
    
    // Processes input received from a mouse input system
    void ProcessMouseMovement(float xoffset, float yoffset, GLboolean constrainPitch = true);
    
    // Processes input received from a mouse scroll-wheel event
    void ProcessMouseScroll(float yoffset);
    
    // Setup functions
    void SetPerspective(float FOVdegree, float near, float far);
    void SetOrthographic(float near, float far);
    
    // Transformation functions
    void TranslateProjection(glm::vec3 trans);
    void TranslateView(glm::vec3 trans);
    void RotateProjection(float angle, glm::vec3 rot);
    void RotateView(float angle, glm::vec3 rot);
    
    // Update functions
    void UpdateView();
    void UpdatePosition(glm::vec3 new_Pos);
    void UpdateCameraOrientation(glm::vec3 new_Orientation);
    
    // Getter functions
    glm::vec3 getCameraOrientation();
    glm::vec3 getCameraUp();
    
    // Input handling
    void EnableInputs(GLFWwindow* window);
    void ProcessKeyboardInput(GLFWwindow* window);
    
private:
    // Utility function to update orientation
    void updateCameraVectors();
};