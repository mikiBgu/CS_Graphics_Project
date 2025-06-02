#include <Camera.h>

void Camera::SetPerspective(float FOVdegree, float near, float far)
{
    m_Aspect = (float) m_Width / (float) m_Height;
    m_FOVdegree = FOVdegree;
    m_Near = near;
    m_Far = far;

    // Set projection matrix
    m_Projection = glm::perspective(glm::radians(FOVdegree), m_Aspect, near, far);
    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
}

void Camera::ProcessKeyboard(Camera_Movement direction, float deltaTime)
{
    float velocity = m_KeySensitivity * deltaTime;
    
    if (direction == FORWARD)
        m_Position += m_Orientation * velocity;
    if (direction == BACKWARD)
        m_Position -= m_Orientation * velocity;
    if (direction == LEFT)
        m_Position -= glm::normalize(glm::cross(m_Orientation, m_Up)) * velocity;
    if (direction == RIGHT)
        m_Position += glm::normalize(glm::cross(m_Orientation, m_Up)) * velocity;
        
    // Update view matrix after movement
    UpdateView();
}

void Camera::ProcessMouseMovement(float xoffset, float yoffset, GLboolean constrainPitch)
{
    xoffset *= m_MouseSensitivity;
    yoffset *= m_MouseSensitivity;

    yaw   += xoffset;
    pitch += yoffset;

    // Make sure pitch stays within constraints
    if (constrainPitch)
    {
        if (pitch > 89.0f)
            pitch = 89.0f;
        if (pitch < -89.0f)
            pitch = -89.0f;
    }

    // Update orientation vector using Euler angles
    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    m_Orientation = glm::normalize(front);
    
    // Update view matrix
    UpdateView();
}

void Camera::ProcessMouseScroll(float yoffset)
{
    Zoom -= yoffset;
    
    // Keep FOV within reasonable limits
    if (Zoom < 1.0f)
        Zoom = 1.0f;
    if (Zoom > 45.0f)
        Zoom = 45.0f;
        
    // Update projection with new FOV
    m_Projection = glm::perspective(glm::radians(Zoom), m_Aspect, m_Near, m_Far);
}

void Camera::UpdateView() 
{
    // Recompute orientation (forward) vector from yaw/pitch
    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    m_Orientation = glm::normalize(front);


    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
}


glm::mat4 Camera::GetViewMatrix() const
{
    return m_View;
}

glm::mat4 Camera::GetProjectionMatrix() const
{
    return m_Projection;
}