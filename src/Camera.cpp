#include <Camera.h>

void Camera::SetPerspective(float FOVdegree, float near, float far)
{
    m_Aspect = (float) m_Width / (float) m_Height;
    m_FOVdegree = FOVdegree;
    m_Near = near;
    m_Far = far;

    // Rest Projection and View matrices
    m_Projection = glm::perspective(glm::radians(FOVdegree), m_Aspect, near, far);
    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
    //deltaTime = glfwGetTime();    
}

void Camera::SetOrthographic(float near, float far)
{
    m_Near = near;
    m_Far = far;

    // Rest Projection and View matrices
    m_Projection = glm::ortho(m_Left, m_Right, m_Bottom, m_Top, near, far);
    m_View = lookAt(m_Position, m_Position + m_Orientation, m_Up);
    //deltaTime = glfwGetTime();
}

void Camera::TranslateProjection(glm::vec3 trans)
{
    m_Projection = glm::translate(m_Projection, trans);
}

void Camera::TranslateView(glm::vec3 trans)
{
    m_View = glm::translate(m_View, trans);
}

void Camera::RotateProjection(float angle, glm::vec3 rot)
{
    m_Projection = glm::rotate(m_Projection, angle, rot);
}

void Camera::RotateView(float angle, glm::vec3 rot)
{
    m_View = glm::rotate(m_View, angle, rot);
}

void Camera::UpdateView()
{
    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
}

void Camera::UpdatePosition(glm::vec3 new_Pos)
{
    m_Position += new_Pos;
    //UpdateView(glm::vec3(0.0f,0.0f,0.0f));
}

void Camera::UpdateCameraOrientation(glm::vec3 new_Orientation)
{
    m_Orientation = new_Orientation;
}

glm::vec3 Camera::getCameraOrientation()
{
    return m_Orientation;
}

glm::vec3 Camera::getCameraUp()
{
    return m_Up;
}

/////////////////////
// Input Callbacks //
/////////////////////

void KeyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods)
{
    Camera* camera = (Camera*) glfwGetWindowUserPointer(window);
    if (!camera) {
        std::cout << "Warning: Camera wasn't set as the Window User Pointer! KeyCallback is skipped" << std::endl;
        return;
    }

    // float currentFrame = glfwGetTime();
    // camera->deltaTime = currentFrame - camera->lastFrame;
    // camera->lastFrame = currentFrame;  

    float sensitivity = camera->m_KeySensitivity * camera->deltaTime * 30;

    if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera->UpdatePosition(sensitivity * camera->getCameraOrientation());
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera->UpdatePosition(-sensitivity * camera->getCameraOrientation());
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera->UpdatePosition(-glm::normalize(glm::cross(camera->getCameraOrientation(), camera->getCameraUp())) * sensitivity);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera->UpdatePosition(glm::normalize(glm::cross(camera->getCameraOrientation(), camera->getCameraUp())) * sensitivity);
    camera->UpdateView();

    // if (action == GLFW_PRESS || action == GLFW_REPEAT)
    // {
    //     switch (key)
    //     {
    //         case GLFW_KEY_W:
    //             camera->UpdatePosition(sensitivity * camera->getCameraOrientation());
    //             break;
    //         case GLFW_KEY_S:
    //             camera->UpdatePosition(-sensitivity * camera->getCameraOrientation());
    //             break;
    //         case GLFW_KEY_A:
    //             camera->UpdatePosition(-glm::normalize(glm::cross(camera->getCameraOrientation(), camera->getCameraUp())) * sensitivity);
    //             break;
    //         case GLFW_KEY_D:
    //             camera->UpdatePosition(glm::normalize(glm::cross(camera->getCameraOrientation(), camera->getCameraUp())) * sensitivity);
    //             break;
    //         default:
    //             break;
    //     }

    //     //camera->UpdateView(glm::vec3(0.0f, 0.0f, -1.0f));
    //     camera->UpdateView();
    // }
}

void CursorPosCallback(GLFWwindow* window, double currMouseX, double currMouseY)
{
    Camera* camera = (Camera*) glfwGetWindowUserPointer(window);
    if (!camera) {
        std::cout << "Warning: Camera wasn't set as the Window User Pointer! KeyCallback is skipped" << std::endl;
        return;
    }

    if (camera->isFirstTime)
    {
        camera->m_OldMouseX = 400.0f;
        camera->m_OldMouseY = 300.0f;
        camera->isFirstTime = false;
    }

    float sensitivity = camera->m_MouseSensitivity;

    camera->m_NewMouseX = currMouseX - camera->m_OldMouseX;
    camera->m_NewMouseY = camera->m_OldMouseY - currMouseY;
    camera->m_OldMouseX = currMouseX;
    camera->m_OldMouseY = currMouseY;

    float xoffset = camera->m_NewMouseX * sensitivity;
    float yoffset = camera->m_NewMouseY * sensitivity;

    camera->yaw += xoffset;
    camera->pitch += yoffset;

    if(camera->pitch > 89.0f)
        camera->pitch = 89.0f;
    if(camera->pitch < -89.0f)
        camera->pitch = -89.0f;

    // if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
    // {
    //glm::mat3 viewRotateInverse = glm::transpose(glm::mat3(camera->GetViewMatrix()));

    //camera->TranslateView(viewRotateInverse * glm::vec3((float) camera->m_NewMouseX * sensitivity, (float) -camera->m_NewMouseY * sensitivity, 0.0f));
    //camera->TranslateProjection(glm::vec3((float) camera->m_NewMouseX * sensitivity, (float) -camera->m_NewMouseY * sensitivity, 0.0f));
    //camera->TranslateView(glm::vec3(cos(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch)), sin(glm::radians(camera->pitch)), sin(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch)))));
    glm::vec3 direction;
    direction.x = cos(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch));
    direction.y = sin(glm::radians(camera->pitch));
    direction.z = sin(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch));
    
    //camera->TranslateProjection(direction);
    //glm::mat4 view = glm::lookAt(camera->m_Position, camera->m_Position + glm::normalize(direction), camera->m_Up);
    //camera->m_view = view;
    camera->UpdateCameraOrientation(direction);
    camera->UpdateView();
    //camera->RotateProjection(direction.y, glm::vec3(0.0f,1.0f,0.0f));
    //camera->RotateProjection(direction.z, glm::vec3(0.0f,0.0f,1.0f));

    // } 
    // else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
    // {
    //     glm::mat3 viewRotateInverse = glm::transpose(glm::mat3(camera->GetViewMatrix()));
    //     camera->RotateView((float) camera->m_NewMouseX * sensitivity, viewRotateInverse * glm::vec3(0.0f, -1.0f, 0.0f));
    //     camera->RotateView((float) camera->m_NewMouseY * sensitivity, viewRotateInverse * glm::vec3(-1.0f, 0.0f, 0.0f));
    // }
    // glm::mat3 viewRotateInverse = glm::transpose(glm::mat3(camera->GetViewMatrix()));
    // camera->TranslateView(viewRotateInverse * glm::vec3(camera->m_NewMouseX * sensitivity, -camera->m_NewMouseY * sensitivity, 0.0f));
}

void ScrollCallback(GLFWwindow* window, double scrollOffsetX, double scrollOffsetY)
{
    Camera* camera = (Camera*) glfwGetWindowUserPointer(window);
    if (!camera) {
        std::cout << "Warning: Camera wasn't set as the Window User Pointer! ScrollCallback is skipped" << std::endl;
        return;
    }

    float sensitivity = camera->m_ScrollSensitivity;

    camera->TranslateView(glm::vec3(0.0f, 0.0f, scrollOffsetY * sensitivity));
}

void Camera::EnableInputs(GLFWwindow* window)
{
    // Set camera as the user pointer for the window
    glfwSetWindowUserPointer(window, this);

    // Handle key inputs
    glfwSetKeyCallback(window, (void(*)(GLFWwindow *, int, int, int, int)) KeyCallback);

    // Handle cursor postion and inputs
    glfwSetCursorPosCallback(window , (void(*)(GLFWwindow *, double, double)) CursorPosCallback);

    // Handle scroll inputs
    glfwSetScrollCallback(window, (void(*)(GLFWwindow *, double, double)) ScrollCallback);
}