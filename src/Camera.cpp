// // #include <Camera.h>

// // void Camera::SetPerspective(float FOVdegree, float near, float far)
// // {
// //     m_Aspect = (float) m_Width / (float) m_Height;
// //     m_FOVdegree = FOVdegree;
// //     m_Near = near;
// //     m_Far = far;

// //     // Rest Projection and View matrices
// //     m_Projection = glm::perspective(glm::radians(FOVdegree), m_Aspect, near, far);
// //     m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
// //     //deltaTime = glfwGetTime();    
// // }

// // void Camera::SetOrthographic(float near, float far)
// // {
// //     m_Near = near;
// //     m_Far = far;

// //     // Rest Projection and View matrices
// //     m_Projection = glm::ortho(m_Left, m_Right, m_Bottom, m_Top, near, far);
// //     m_View = lookAt(m_Position, m_Position + m_Orientation, m_Up);
// //     //deltaTime = glfwGetTime();
// // }

// // void Camera::TranslateProjection(glm::vec3 trans)
// // {
// //     m_Projection = glm::translate(m_Projection, trans);
// // }

// // void Camera::TranslateView(glm::vec3 trans)
// // {
// //     m_View = glm::translate(m_View, trans);
// // }

// // void Camera::RotateProjection(float angle, glm::vec3 rot)
// // {
// //     m_Projection = glm::rotate(m_Projection, angle, rot);
// // }

// // void Camera::RotateView(float angle, glm::vec3 rot)
// // {
// //     m_View = glm::rotate(m_View, angle, rot);
// // }

// // void Camera::UpdateView()
// // {
// //     m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
// // }

// // void Camera::UpdatePosition(glm::vec3 new_Pos)
// // {
// //     m_Position += new_Pos;
// //     //UpdateView(glm::vec3(0.0f,0.0f,0.0f));
// // }

// // void Camera::UpdateCameraOrientation(glm::vec3 new_Orientation)
// // {
// //     m_Orientation = new_Orientation;
// // }

// // glm::vec3 Camera::getCameraOrientation()
// // {
// //     return m_Orientation;
// // }

// // glm::vec3 Camera::getCameraUp()
// // {
// //     return m_Up;
// // }

// // /////////////////////
// // // Input Callbacks //
// // /////////////////////

// // void KeyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods)
// // {
// //     Camera* camera = (Camera*) glfwGetWindowUserPointer(window);
// //     if (!camera) {
// //         std::cout << "Warning: Camera wasn't set as the Window User Pointer! KeyCallback is skipped" << std::endl;
// //         return;
// //     }

// //     // float currentFrame = glfwGetTime();
// //     // camera->deltaTime = currentFrame - camera->lastFrame;
// //     // camera->lastFrame = currentFrame;  

// //     float sensitivity = camera->m_KeySensitivity * camera->deltaTime * 30;

// //     if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
// //         camera->UpdatePosition(sensitivity * camera->getCameraOrientation());
// //     if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
// //         camera->UpdatePosition(-sensitivity * camera->getCameraOrientation());
// //     if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
// //         camera->UpdatePosition(-glm::normalize(glm::cross(camera->getCameraOrientation(), camera->getCameraUp())) * sensitivity);
// //     if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
// //         camera->UpdatePosition(glm::normalize(glm::cross(camera->getCameraOrientation(), camera->getCameraUp())) * sensitivity);
// //     camera->UpdateView();

// //     // if (action == GLFW_PRESS || action == GLFW_REPEAT)
// //     // {
// //     //     switch (key)
// //     //     {
// //     //         case GLFW_KEY_W:
// //     //             camera->UpdatePosition(sensitivity * camera->getCameraOrientation());
// //     //             break;
// //     //         case GLFW_KEY_S:
// //     //             camera->UpdatePosition(-sensitivity * camera->getCameraOrientation());
// //     //             break;
// //     //         case GLFW_KEY_A:
// //     //             camera->UpdatePosition(-glm::normalize(glm::cross(camera->getCameraOrientation(), camera->getCameraUp())) * sensitivity);
// //     //             break;
// //     //         case GLFW_KEY_D:
// //     //             camera->UpdatePosition(glm::normalize(glm::cross(camera->getCameraOrientation(), camera->getCameraUp())) * sensitivity);
// //     //             break;
// //     //         default:
// //     //             break;
// //     //     }

// //     //     //camera->UpdateView(glm::vec3(0.0f, 0.0f, -1.0f));
// //     //     camera->UpdateView();
// //     // }
// // }

// // void CursorPosCallback(GLFWwindow* window, double currMouseX, double currMouseY)
// // {
// //     Camera* camera = (Camera*) glfwGetWindowUserPointer(window);
// //     if (!camera) {
// //         std::cout << "Warning: Camera wasn't set as the Window User Pointer! KeyCallback is skipped" << std::endl;
// //         return;
// //     }

// //     if (camera->isFirstTime)
// //     {
// //         camera->m_OldMouseX = 400.0f;
// //         camera->m_OldMouseY = 300.0f;
// //         camera->isFirstTime = false;
// //     }

// //     float sensitivity = camera->m_MouseSensitivity;

// //     camera->m_NewMouseX = currMouseX - camera->m_OldMouseX;
// //     camera->m_NewMouseY = camera->m_OldMouseY - currMouseY;
// //     camera->m_OldMouseX = currMouseX;
// //     camera->m_OldMouseY = currMouseY;

// //     float xoffset = camera->m_NewMouseX * sensitivity;
// //     float yoffset = camera->m_NewMouseY * sensitivity;

// //     camera->yaw += xoffset;
// //     camera->pitch += yoffset;

// //     if(camera->pitch > 89.0f)
// //         camera->pitch = 89.0f;
// //     if(camera->pitch < -89.0f)
// //         camera->pitch = -89.0f;

// //     // if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
// //     // {
// //     //glm::mat3 viewRotateInverse = glm::transpose(glm::mat3(camera->GetViewMatrix()));

// //     //camera->TranslateView(viewRotateInverse * glm::vec3((float) camera->m_NewMouseX * sensitivity, (float) -camera->m_NewMouseY * sensitivity, 0.0f));
// //     //camera->TranslateProjection(glm::vec3((float) camera->m_NewMouseX * sensitivity, (float) -camera->m_NewMouseY * sensitivity, 0.0f));
// //     //camera->TranslateView(glm::vec3(cos(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch)), sin(glm::radians(camera->pitch)), sin(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch)))));
// //     glm::vec3 direction;
// //     direction.x = cos(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch));
// //     direction.y = sin(glm::radians(camera->pitch));
// //     direction.z = sin(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch));
    
// //     //camera->TranslateProjection(direction);
// //     //glm::mat4 view = glm::lookAt(camera->m_Position, camera->m_Position + glm::normalize(direction), camera->m_Up);
// //     //camera->m_view = view;
// //     camera->UpdateCameraOrientation(direction);
// //     camera->UpdateView();
// //     //camera->RotateProjection(direction.y, glm::vec3(0.0f,1.0f,0.0f));
// //     //camera->RotateProjection(direction.z, glm::vec3(0.0f,0.0f,1.0f));

// //     // } 
// //     // else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
// //     // {
// //     //     glm::mat3 viewRotateInverse = glm::transpose(glm::mat3(camera->GetViewMatrix()));
// //     //     camera->RotateView((float) camera->m_NewMouseX * sensitivity, viewRotateInverse * glm::vec3(0.0f, -1.0f, 0.0f));
// //     //     camera->RotateView((float) camera->m_NewMouseY * sensitivity, viewRotateInverse * glm::vec3(-1.0f, 0.0f, 0.0f));
// //     // }
// //     // glm::mat3 viewRotateInverse = glm::transpose(glm::mat3(camera->GetViewMatrix()));
// //     // camera->TranslateView(viewRotateInverse * glm::vec3(camera->m_NewMouseX * sensitivity, -camera->m_NewMouseY * sensitivity, 0.0f));
// // }

// // void ScrollCallback(GLFWwindow* window, double scrollOffsetX, double scrollOffsetY)
// // {
// //     Camera* camera = (Camera*) glfwGetWindowUserPointer(window);
// //     if (!camera) {
// //         std::cout << "Warning: Camera wasn't set as the Window User Pointer! ScrollCallback is skipped" << std::endl;
// //         return;
// //     }

// //     float sensitivity = camera->m_ScrollSensitivity;

// //     camera->TranslateView(glm::vec3(0.0f, 0.0f, scrollOffsetY * sensitivity));
// // }

// // void Camera::EnableInputs(GLFWwindow* window)
// // {
// //     // Set camera as the user pointer for the window
// //     glfwSetWindowUserPointer(window, this);

// //     // Handle key inputs
// //     glfwSetKeyCallback(window, (void(*)(GLFWwindow *, int, int, int, int)) KeyCallback);

// //     // Handle cursor postion and inputs
// //     glfwSetCursorPosCallback(window , (void(*)(GLFWwindow *, double, double)) CursorPosCallback);

// //     // Handle scroll inputs
// //     glfwSetScrollCallback(window, (void(*)(GLFWwindow *, double, double)) ScrollCallback);
// // }

// #include <Camera.h>

// void Camera::SetPerspective(float FOVdegree, float near, float far)
// {
//     m_Aspect = (float) m_Width / (float) m_Height;
//     m_FOVdegree = FOVdegree;
//     m_Near = near;
//     m_Far = far;

//     // Rest Projection and View matrices
//     m_Projection = glm::perspective(glm::radians(FOVdegree), m_Aspect, near, far);
//     m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
// }

// void Camera::SetOrthographic(float near, float far)
// {
//     m_Near = near;
//     m_Far = far;

//     // Rest Projection and View matrices
//     m_Projection = glm::ortho(m_Left, m_Right, m_Bottom, m_Top, near, far);
//     m_View = lookAt(m_Position, m_Position + m_Orientation, m_Up);
// }

// void Camera::TranslateProjection(glm::vec3 trans)
// {
//     m_Position = trans; // Directly set position instead of translating matrix
//     UpdateView();       // Update view matrix immediately
// }

// void Camera::TranslateView(glm::vec3 trans)
// {
//     m_Position += trans; // Add to position
//     UpdateView();        // Update view matrix
// }

// void Camera::RotateProjection(float angle, glm::vec3 rot)
// {
//     m_Projection = glm::rotate(m_Projection, angle, rot);
// }

// void Camera::RotateView(float angle, glm::vec3 rot)
// {
//     m_View = glm::rotate(m_View, angle, rot);
// }

// void Camera::UpdateView()
// {
//     m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
// }

// void Camera::UpdatePosition(glm::vec3 new_Pos)
// {
//     m_Position += new_Pos;
//     UpdateView();  // Update view right away for smoother movement
// }

// void Camera::UpdateCameraOrientation(glm::vec3 new_Orientation)
// {
//     m_Orientation = glm::normalize(new_Orientation); // Ensure normalized direction
//     UpdateView();  // Update view right away
// }

// glm::vec3 Camera::getCameraOrientation()
// {
//     return m_Orientation;
// }

// glm::vec3 Camera::getCameraUp()
// {
//     return m_Up;
// }

// /////////////////////
// // Input Callbacks //
// /////////////////////

// void KeyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods)
// {
//     // This function is now only for handling key presses that are not movement related
//     // Movement is handled in the ProcessKeyboardInput function called every frame
// }

// // New continuous input processing function - call this from your main loop
// void Camera::ProcessKeyboardInput(GLFWwindow* window)
// {
//     // Apply smoother acceleration-based movement
//     const float acceleration = 50.0f * deltaTime; // Adjust this value for faster/slower acceleration
//     const float maxSpeed = m_KeySensitivity * 1.0f; // Maximum movement speed
//     const float dampingFactor = 0.95f; // Damping for smooth deceleration (slightly lower for more responsive feel)

//     // Get the key states
//     bool forwardPressed = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
//     bool backwardPressed = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
//     bool leftPressed = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
//     bool rightPressed = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
//     bool upPressed = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
//     bool downPressed = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
    
//     // Update velocities with acceleration or damping
//     if (forwardPressed) m_Velocity.z += acceleration;
//     else if (backwardPressed) m_Velocity.z -= acceleration;
//     else m_Velocity.z *= dampingFactor;
    
//     if (rightPressed) m_Velocity.x += acceleration;
//     else if (leftPressed) m_Velocity.x -= acceleration;
//     else m_Velocity.x *= dampingFactor;
    
//     if (upPressed) m_Velocity.y += acceleration;
//     else if (downPressed) m_Velocity.y -= acceleration;
//     else m_Velocity.y *= dampingFactor;
    
//     // Clamp velocities to max speed
//     m_Velocity.x = std::max(-maxSpeed, std::min(m_Velocity.x, maxSpeed));
//     m_Velocity.y = std::max(-maxSpeed, std::min(m_Velocity.y, maxSpeed));
//     m_Velocity.z = std::max(-maxSpeed, std::min(m_Velocity.z, maxSpeed));
    
//     // Apply velocity to position
//     glm::vec3 forward = m_Orientation * m_Velocity.z;
//     glm::vec3 right = glm::normalize(glm::cross(m_Orientation, m_Up)) * m_Velocity.x;
//     glm::vec3 up = m_Up * m_Velocity.y;
    
//     // Update position
//     m_Position += forward + right + up;
    
//     // Update the view matrix
//     UpdateView();
// }

// void CursorPosCallback(GLFWwindow* window, double currMouseX, double currMouseY)
// {
//     Camera* camera = (Camera*) glfwGetWindowUserPointer(window);
//     if (!camera) {
//         std::cout << "Warning: Camera wasn't set as the Window User Pointer! CursorPosCallback is skipped" << std::endl;
//         return;
//     }

//     if (camera->isFirstTime)
//     {
//         camera->m_OldMouseX = currMouseX;
//         camera->m_OldMouseY = currMouseY;
//         camera->isFirstTime = false;
//         return; // Skip first frame to avoid jumping
//     }

//     // Calculate mouse movement delta with improved smoothing
//     float xoffset = currMouseX - camera->m_OldMouseX;
//     float yoffset = camera->m_OldMouseY - currMouseY; // Reversed since y-coordinates range from bottom to top
    
//     // Update old mouse position
//     camera->m_OldMouseX = currMouseX;
//     camera->m_OldMouseY = currMouseY;
    
//     // Apply mouse smoothing
//     xoffset *= camera->m_MouseSensitivity;
//     yoffset *= camera->m_MouseSensitivity;
    
//     // Apply EMA smoothing for mouse movement
//     const float smoothFactor = 0.5f; // Adjust for more/less smoothing (0-1)
//     camera->m_SmoothX = camera->m_SmoothX * (1.0f - smoothFactor) + xoffset * smoothFactor;
//     camera->m_SmoothY = camera->m_SmoothY * (1.0f - smoothFactor) + yoffset * smoothFactor;
    
//     // Update Euler angles with smoothed values
//     camera->yaw += camera->m_SmoothX;
//     camera->pitch += camera->m_SmoothY;

//     // Constrain pitch
//     if (camera->pitch > 89.0f)
//         camera->pitch = 89.0f;
//     if (camera->pitch < -89.0f)
//         camera->pitch = -89.0f;

//     // Calculate new orientation
//     glm::vec3 direction;
//     direction.x = cos(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch));
//     direction.y = sin(glm::radians(camera->pitch));
//     direction.z = sin(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch));
    
//     // Update camera orientation and view
//     camera->UpdateCameraOrientation(glm::normalize(direction));
// }

// void ScrollCallback(GLFWwindow* window, double scrollOffsetX, double scrollOffsetY)
// {
//     Camera* camera = (Camera*) glfwGetWindowUserPointer(window);
//     if (!camera) {
//         std::cout << "Warning: Camera wasn't set as the Window User Pointer! ScrollCallback is skipped" << std::endl;
//         return;
//     }

//     float sensitivity = camera->m_ScrollSensitivity;
    
//     // Adjust FOV for zoom effect (smoother than just translating)
//     camera->m_FOVdegree -= (float)scrollOffsetY * sensitivity;
    
//     // Constrain FOV
//     if (camera->m_FOVdegree < 1.0f)
//         camera->m_FOVdegree = 1.0f;
//     if (camera->m_FOVdegree > 120.0f)
//         camera->m_FOVdegree = 120.0f;
    
//     // Update projection matrix with new FOV
//     camera->m_Projection = glm::perspective(glm::radians(camera->m_FOVdegree), 
//                                           camera->m_Aspect, 
//                                           camera->m_Near, 
//                                           camera->m_Far);
// }

// void Camera::EnableInputs(GLFWwindow* window)
// {
//     // Set camera as the user pointer for the window
//     glfwSetWindowUserPointer(window, this);

//     // Handle key inputs - key callback is now mainly for non-movement keys
//     glfwSetKeyCallback(window, (void(*)(GLFWwindow *, int, int, int, int)) KeyCallback);

//     // Handle cursor position and inputs
//     glfwSetCursorPosCallback(window, (void(*)(GLFWwindow *, double, double)) CursorPosCallback);

//     // Handle scroll inputs
//     glfwSetScrollCallback(window, (void(*)(GLFWwindow *, double, double)) ScrollCallback);
    
//     // Initialize velocity vector
//     m_Velocity = glm::vec3(0.0f);
    
//     // Initialize smooth values
//     m_SmoothX = 0.0f;
//     m_SmoothY = 0.0f;
// }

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
    float velocity = m_KeySensitivity * deltaTime * 100;
    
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