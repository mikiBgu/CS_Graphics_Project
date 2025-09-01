// ------------------------------ main.cpp ---------------------------------
// Stage A – dual‑viewport navigation with recording & screenshots.
// Single shader (basic.shader) with 'mode' uniform: 0=terrain,1=flat-color.
// ----------------------------------------------------------------------------

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>  // Add this for std::fmod

#include "Shader.h"
#include "Camera.h"
#include "Dem.h"
#include "P3PSolver.h"

#include <iostream>
#include <vector>
#include <limits>


#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static const unsigned int SCR_WIDTH = 1280;
static const unsigned int SCR_HEIGHT = 720;
float deltaTime = 0.0f, lastFrame = 0.0f;

Camera camera_view(
    glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.f,1.f,0.f), -135.f, -20.f);
Camera camera_global(
    glm::vec3(500.0f, 500.0f, 500.0f), glm::vec3(0.f,1.f,0.f), -135.f, -20.f);
Camera camera_calculated(  // New camera for storing calculated position
    glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.f,1.f,0.f), -135.f, -20.f);
Camera* activeCam = &camera_view;

struct Pose { glm::vec3 pos; glm::quat rot; };
std::vector<Pose> path;
bool recording = false;
bool firstMouse = true;
double lastX=SCR_WIDTH*0.5, lastY=SCR_HEIGHT*0.5;
bool wireframe=false;
bool showCalculatedView = false;  // Flag to control showing calculated view

// New struct for camera positions and vector to store them
struct CameraPosition {
    glm::vec3 position;
    glm::vec3 orientation;
    float yaw;
    float pitch;
};
std::vector<CameraPosition> cameraPositions;
size_t currentPositionIndex = 0;

// Playback mode variables
bool playbackMode = false;
bool ctrlROk = true;

// Replace the single picked position with a vector of picked positions
struct PickedPoint {
    glm::vec3 worldPosition;  // 3D world position
    glm::vec2 mousePosition;  // Relative mouse coordinates (x,y)
    glm::vec3 color;         // Color for visualization
};
std::vector<PickedPoint> pickedPoints;
bool colorPickingMode = false;

// Framebuffer for color picking
GLuint pickingFBO = 0;
GLuint pickingTexture = 0;
GLuint pickingDepthBuffer = 0;

// prototypes
void processInput(GLFWwindow*);
void mouse_callback(GLFWwindow*,double,double);
void scroll_callback(GLFWwindow*,double,double);
void framebuffer_size_callback(GLFWwindow*,int,int);
void InitializePickingFramebuffer();

// Add this function to create a sphere mesh
void CreateSphereMesh(std::vector<float>& vertices, std::vector<unsigned int>& indices, float radius, int sectors, int stacks) {
    vertices.clear();
    indices.clear();
    
    // Generate vertices
    for (int i = 0; i <= stacks; ++i) {
        float stackAngle = M_PI / 2 - i * M_PI / stacks;
        float xy = radius * cosf(stackAngle);
        float z = radius * sinf(stackAngle);
        
        for (int j = 0; j <= sectors; ++j) {
            float sectorAngle = j * 2 * M_PI / sectors;
            float x = xy * cosf(sectorAngle);
            float y = xy * sinf(sectorAngle);
            
            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);
        }
    }
    
    // Generate indices
    for (int i = 0; i < stacks; ++i) {
        int k1 = i * (sectors + 1);
        int k2 = k1 + sectors + 1;
        
        for (int j = 0; j < sectors; ++j, ++k1, ++k2) {
            if (i != 0) {
                indices.push_back(k1);
                indices.push_back(k2);
                indices.push_back(k1 + 1);
            }
            
            if (i != (stacks - 1)) {
                indices.push_back(k1 + 1);
                indices.push_back(k2);
                indices.push_back(k2 + 1);
            }
        }
    }
}

// Modify DrawPickedPoint to draw spheres
void DrawPickedPoints(Shader& shader, const glm::mat4& mvp) {
    if (pickedPoints.empty()) return;
    
    // Create sphere mesh (only once)
    static std::vector<float> sphereVertices;
    static std::vector<unsigned int> sphereIndices;
    static bool sphereCreated = false;
    
    if (!sphereCreated) {
        CreateSphereMesh(sphereVertices, sphereIndices, 2.0f, 16, 16);
        sphereCreated = true;
    }
    
    // Create and bind VAO/VBO for the sphere
    GLuint vao, vbo, ebo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sphereVertices.size() * sizeof(float), sphereVertices.data(), GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sphereIndices.size() * sizeof(unsigned int), sphereIndices.data(), GL_STATIC_DRAW);
    
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
    
    // Draw each picked point
    shader.Bind();
    shader.SetUniform1i("mode", 1);
    
    for (const auto& point : pickedPoints) {
        shader.SetUniform4f("u_Color", glm::vec4(point.color, 1.0f));
        glm::mat4 model = glm::translate(glm::mat4(1.0f), point.worldPosition);
        shader.SetUniformMat4f("u_MVP", mvp * model);
        glDrawElements(GL_TRIANGLES, sphereIndices.size(), GL_UNSIGNED_INT, 0);
    }
    
    // Cleanup
    glDeleteBuffers(1, &ebo);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}

// Add mouse button callback function
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (colorPickingMode && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        
        // Check if click is in the right viewport
        if (xpos < SCR_WIDTH/2) {
            return; // Ignore clicks in left viewport
        }
        
        // Convert window coordinates to viewport coordinates for right viewport
        int viewportX = (int)xpos - SCR_WIDTH/2;  // Adjust for right viewport
        int viewportY = SCR_HEIGHT - (int)ypos;   // Flip Y coordinate
        
        // Read from picking framebuffer
        glBindFramebuffer(GL_READ_FRAMEBUFFER, pickingFBO);
        float pixel[4];
        glReadPixels(viewportX, viewportY, 1, 1, GL_RGBA, GL_FLOAT, pixel);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        
        // Convert color back to world position
        glm::vec3 worldPos = glm::vec3(
            pixel[0] * 2000.0f - 1000.0f,
            pixel[1] * 2000.0f - 1000.0f,
            pixel[2] * 2000.0f - 1000.0f
        );
        
        // Calculate relative mouse position (normalized to -1 to 1)
        glm::vec2 mousePos = glm::vec2(
            (viewportX / (float)(SCR_WIDTH/2)) * 2.0f - 1.0f,
            (viewportY / (float)SCR_HEIGHT) * 2.0f - 1.0f
        );
        
        // Generate a unique color for this point
        glm::vec3 color = glm::vec3(
            std::fmod(pickedPoints.size() * 0.1f, 1.0f),
            std::fmod(pickedPoints.size() * 0.2f, 1.0f),
            std::fmod(pickedPoints.size() * 0.3f, 1.0f)
        );
        
        std::cout << "\n=== POINT PICKING DEBUG ===" << std::endl;
        std::cout << "Mouse click at window coords: (" << xpos << ", " << ypos << ")" << std::endl;
        std::cout << "Viewport coords: (" << viewportX << ", " << viewportY << ")" << std::endl;
        std::cout << "Pixel color: (" << pixel[0] << ", " << pixel[1] << ", " << pixel[2] << ", " << pixel[3] << ")" << std::endl;
        std::cout << "World position: (" << worldPos.x << ", " << worldPos.y << ", " << worldPos.z << ")" << std::endl;
        std::cout << "Normalized mouse position: (" << mousePos.x << ", " << mousePos.y << ")" << std::endl;
        std::cout << "Total points picked: " << pickedPoints.size() + 1 << std::endl;
        
        pickedPoints.push_back({worldPos, mousePos, color});
    }
}

// Function to create arrow vertices
void CreateArrowMesh(std::vector<float>& vertices, std::vector<unsigned int>& indices, float length = 20.0f) {
    vertices.clear();
    indices.clear();
    
    // Arrow shaft (cylinder)
    const int segments = 8;  // Number of segments for the cylinder
    const float radius = length * 0.05f;  // Shaft radius
    const float shaftLength = length * 0.7f;  // Length of the shaft
    
    // Create cylinder vertices
    for (int i = 0; i <= segments; i++) {
        float angle = (float)i / segments * 2.0f * M_PI;
        float x = cos(angle) * radius;
        float y = sin(angle) * radius;
        
        // Start of cylinder
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(0.0f);
        
        // End of cylinder
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(-shaftLength);
    }
    
    // Create cylinder indices
    for (int i = 0; i < segments; i++) {
        int base = i * 2;
        // First triangle
        indices.push_back(base);
        indices.push_back(base + 1);
        indices.push_back(base + 2);
        // Second triangle
        indices.push_back(base + 1);
        indices.push_back(base + 3);
        indices.push_back(base + 2);
    }
    
    // Arrow head (cone)
    //const float coneLength = length * 0.3f;  // Length of the cone
    const float coneRadius = length * 0.1f;  // Base radius of the cone
    const int coneSegments = 8;  // Number of segments for the cone
    
    // Cone tip
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(-length);
    
    // Create cone base vertices
    for (int i = 0; i < coneSegments; i++) {
        float angle = (float)i / coneSegments * 2.0f * M_PI;
        float x = cos(angle) * coneRadius;
        float y = sin(angle) * coneRadius;
        
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(-shaftLength);
    }
    
    // Create cone indices
    int coneTipIndex = vertices.size() / 3 - coneSegments - 1;
    for (int i = 0; i < coneSegments; i++) {
        indices.push_back(coneTipIndex);
        indices.push_back(coneTipIndex + 1 + i);
        indices.push_back(coneTipIndex + 1 + ((i + 1) % coneSegments));
    }
}

// Function to draw camera arrows
void DrawCameraArrows(Shader& shader, const glm::mat4& mvp) {
    static std::vector<float> arrowVertices;
    static std::vector<unsigned int> arrowIndices;
    static bool arrowCreated = false;
    
    if (!arrowCreated) {
        CreateArrowMesh(arrowVertices, arrowIndices);
        arrowCreated = true;
    }
    
    // Create and bind VAO/VBO for the arrow
    GLuint vao, vbo, ebo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, arrowVertices.size() * sizeof(float), arrowVertices.data(), GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, arrowIndices.size() * sizeof(unsigned int), arrowIndices.data(), GL_STATIC_DRAW);
    
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
    
    // Draw real camera arrow (red)
    shader.Bind();
    shader.SetUniform1i("mode", 1);
    shader.SetUniform4f("u_Color", glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
    
    glm::mat4 modelReal = glm::translate(glm::mat4(1.0f), camera_view.m_Position);
    modelReal = modelReal * glm::mat4(glm::quatLookAt(camera_view.m_Orientation, glm::vec3(0.0f, 1.0f, 0.0f)));
    shader.SetUniformMat4f("u_MVP", mvp * modelReal);
    glDrawElements(GL_TRIANGLES, arrowIndices.size(), GL_UNSIGNED_INT, 0);
    
    // Draw calculated camera arrow (green)
    shader.SetUniform4f("u_Color", glm::vec4(0.0f, 1.0f, 0.0f, 1.0f));
    
    glm::mat4 modelCalc = glm::translate(glm::mat4(1.0f), camera_calculated.m_Position);
    modelCalc = modelCalc * glm::mat4(glm::quatLookAt(camera_calculated.m_Orientation, glm::vec3(0.0f, 1.0f, 0.0f)));
    shader.SetUniformMat4f("u_MVP", mvp * modelCalc);
    glDrawElements(GL_TRIANGLES, arrowIndices.size(), GL_UNSIGNED_INT, 0);
    
    // Cleanup
    glDeleteBuffers(1, &ebo);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}

int main(){
    // GLFW init
    if(!glfwInit()){ std::cerr<<"GLFW init failed"<<std::endl; return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,GL_TRUE);
#endif
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH,SCR_HEIGHT,"DEM Nav",nullptr,nullptr);
    if(!window){ std::cerr<<"Window creation failed"<<std::endl; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window,framebuffer_size_callback);
    glfwSetCursorPosCallback(window,mouse_callback);
    glfwSetScrollCallback(window,scroll_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){ std::cerr<<"GLAD init failed"<<std::endl; return -1; }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);  // Enable blending globally
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // resources
    Shader shader("res/shaders/basic.shader");
    Dem terrain("res/dems/square_height_map.jpeg");

    // cube setup
    float cubeV[] = { /* 36*3 positions as before */
        -0.5f,-0.5f,-0.5f, 0.5f,-0.5f,-0.5f, 0.5f, 0.5f,-0.5f,
        // ... (remaining positions) ...
    };
    GLuint vao,vbo;
    glGenVertexArrays(1,&vao);
    glGenBuffers(1,&vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(cubeV),cubeV,GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,0,(void*)0);
    glBindVertexArray(0);

    std::cout<<"Controls: Tab,WASD+,.:,R,P,Space,Esc"<<std::endl;

    InitializePickingFramebuffer();

    while(!glfwWindowShouldClose(window)){
        float now = (float)glfwGetTime();
        deltaTime = now - lastFrame;
        lastFrame = now;
        processInput(window);

        if (colorPickingMode) {
            // First pass: Render to picking framebuffer
            glBindFramebuffer(GL_FRAMEBUFFER, pickingFBO);
            glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            // Render right viewport only for picking
            glViewport(0, 0, SCR_WIDTH/2, SCR_HEIGHT);  // Match right viewport size
            shader.Bind();
            shader.SetUniform1i("mode", 2);  // Color picking mode
            glm::mat4 projR = glm::perspective(glm::radians(camera_view.Zoom), (float)(SCR_WIDTH/2) / (float)SCR_HEIGHT, 0.1f, 10000.f);
            glm::mat4 viewR = camera_view.GetViewMatrix();
            shader.SetUniformMat4f("u_MVP", projR * viewR);
            terrain.Draw(shader);

            // Switch back to default framebuffer
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        // Regular rendering
        glClearColor(0.1f,0.1f,0.1f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

        // -------- LEFT: GLOBAL VIEW --------
        glViewport(0,0,SCR_WIDTH/2,SCR_HEIGHT);
        shader.Bind();
        // TERRAIN PASS
        shader.SetUniform1i("mode", 0);
        glm::mat4 projL = glm::perspective(glm::radians(camera_global.Zoom), (float)(SCR_WIDTH/2) / (float)SCR_HEIGHT, 0.1f, 10000.f);
        glm::mat4 viewL = camera_global.GetViewMatrix();
        shader.SetUniformMat4f("u_MVP", projL * viewL);
        terrain.Draw(shader);
        
        // FLIGHT PATH PASS
        if(!path.empty()){
            std::vector<glm::vec3> pts;
            for(auto &p: path) pts.push_back(p.pos);
            GLuint lVAO,lVBO;
            glGenVertexArrays(1,&lVAO); glGenBuffers(1,&lVBO);
            glBindVertexArray(lVAO);
            glBindBuffer(GL_ARRAY_BUFFER,lVBO);
            glBufferData(GL_ARRAY_BUFFER, pts.size()*sizeof(glm::vec3), pts.data(), GL_STATIC_DRAW);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,0,(void*)0);
            glDisable(GL_DEPTH_TEST);
            shader.Bind();
            shader.SetUniform1i("mode",1);
            shader.SetUniform4f("u_Color", glm::vec4(1,1,0,1));
            glDrawArrays(GL_LINE_STRIP,0,pts.size());
            glEnable(GL_DEPTH_TEST);
            glDeleteBuffers(1,&lVBO); glDeleteVertexArrays(1,&lVAO);
        }
        
        // Draw picked points in left viewport
        DrawPickedPoints(shader, projL * viewL);

        // Draw camera arrows in left viewport
        DrawCameraArrows(shader, projL * viewL);

        // -------- RIGHT: FIRST-PERSON VIEW --------
        glViewport(SCR_WIDTH/2,0,SCR_WIDTH/2,SCR_HEIGHT);
        shader.Bind();
        
        // Draw terrain with real camera view
        glm::mat4 projR = glm::perspective(glm::radians(camera_view.Zoom), (float)(SCR_WIDTH/2) / (float)SCR_HEIGHT, 0.1f, 10000.f);
        glm::mat4 viewR = camera_view.GetViewMatrix();
        shader.SetUniformMat4f("u_MVP", projR * viewR);
        shader.SetUniform1i("mode", 0);  // Normal terrain mode
        terrain.Draw(shader);

        // If we have a calculated view, draw it with wireframe effect
        if (showCalculatedView) {
            // Enable blending
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            
            // Draw terrain with calculated camera view
            glm::mat4 viewCalc = camera_calculated.GetViewMatrix();
            shader.SetUniformMat4f("u_MVP", projR * viewCalc);
            shader.SetUniform1i("mode", 0);  // Use flat color mode
            //shader.SetUniform4f("u_Color", glm::vec4(1.0f, 0.0f, 0.0f, 0.5f));  // Semi-transparent red
            terrain.Draw(shader);
            
            // Disable blending
            glDisable(GL_BLEND);
        }

        // Draw all picked points
        DrawPickedPoints(shader, projR * viewR);

        glfwSwapBuffers(window);
        glfwPollEvents();

        if(recording) path.push_back({ camera_view.m_Position, glm::quat_cast(camera_view.GetViewMatrix()) });
    }

    glDeleteVertexArrays(1,&vao);
    glDeleteBuffers(1,&vbo);
    
    // Clean up picking framebuffer resources
    glDeleteFramebuffers(1, &pickingFBO);
    glDeleteTextures(1, &pickingTexture);
    glDeleteRenderbuffers(1, &pickingDepthBuffer);
    
    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow* win){
    if(glfwGetKey(win,GLFW_KEY_ESCAPE)==GLFW_PRESS) glfwSetWindowShouldClose(win,true);
    static bool tabOk=true;
    if(glfwGetKey(win,GLFW_KEY_TAB)==GLFW_PRESS&&tabOk){activeCam=(activeCam==&camera_view?&camera_global:&camera_view);tabOk=false;}
    if(glfwGetKey(win,GLFW_KEY_TAB)==GLFW_RELEASE) tabOk=true;

    // Handle Ctrl+R for playback mode
    if(glfwGetKey(win,GLFW_KEY_LEFT_CONTROL)==GLFW_PRESS && glfwGetKey(win,GLFW_KEY_R)==GLFW_PRESS && ctrlROk) {
        playbackMode = !playbackMode;
        if(playbackMode) {
            // Disable recording mode when entering playback
            recording = false;
            std::cout << "[Playback] Mode ON - Use arrow keys to navigate positions (current index: " << currentPositionIndex << ")" << std::endl;
            std::cout << "[Debug] Current Camera 3D Position: (" << camera_view.m_Position.x << ", " << camera_view.m_Position.y << ", " << camera_view.m_Position.z << ")" << std::endl;
        } else {
            std::cout << "[Playback] Mode OFF" << std::endl;
        }
        ctrlROk = false;
    }
    if(glfwGetKey(win,GLFW_KEY_R)==GLFW_RELEASE) ctrlROk = true;

    // Only process normal camera movement if not in playback mode
    if(!playbackMode) {
        if(glfwGetKey(win,GLFW_KEY_W)==GLFW_PRESS) activeCam->ProcessKeyboard(FORWARD,deltaTime);
        if(glfwGetKey(win,GLFW_KEY_S)==GLFW_PRESS) activeCam->ProcessKeyboard(BACKWARD,deltaTime);
        if(glfwGetKey(win,GLFW_KEY_A)==GLFW_PRESS) activeCam->ProcessKeyboard(LEFT,deltaTime);
        if(glfwGetKey(win,GLFW_KEY_D)==GLFW_PRESS) activeCam->ProcessKeyboard(RIGHT,deltaTime);
    } else {
        // Handle arrow keys in playback mode
        static bool leftOk = true, rightOk = true;
        
        if(glfwGetKey(win,GLFW_KEY_LEFT)==GLFW_PRESS && leftOk) {
            if(currentPositionIndex > 0) {
                currentPositionIndex--;
                // Update camera to selected position
                const CameraPosition& pos = cameraPositions[currentPositionIndex];
                camera_view.m_Position = pos.position;
                camera_view.m_Orientation = pos.orientation;
                camera_view.yaw = pos.yaw;
                camera_view.pitch = pos.pitch;
                camera_view.UpdateView();
                std::cout << "[Playback] Position " << currentPositionIndex << " of " << cameraPositions.size()-1 << std::endl;
                std::cout << "[Debug] Camera 3D Position: (" << camera_view.m_Position.x << ", " << camera_view.m_Position.y << ", " << camera_view.m_Position.z << ")" << std::endl;
            }
            leftOk = false;
        }
        if(glfwGetKey(win,GLFW_KEY_LEFT)==GLFW_RELEASE) leftOk = true;
        
        if(glfwGetKey(win,GLFW_KEY_RIGHT)==GLFW_PRESS && rightOk) {
            if(currentPositionIndex < cameraPositions.size()-1) {
                currentPositionIndex++;
                // Update camera to selected position
                const CameraPosition& pos = cameraPositions[currentPositionIndex];
                camera_view.m_Position = pos.position;
                camera_view.m_Orientation = pos.orientation;
                camera_view.yaw = pos.yaw;
                camera_view.pitch = pos.pitch;
                camera_view.UpdateView();
                std::cout << "[Playback] Position " << currentPositionIndex << " of " << cameraPositions.size()-1 << std::endl;
                std::cout << "[Debug] Camera 3D Position: (" << camera_view.m_Position.x << ", " << camera_view.m_Position.y << ", " << camera_view.m_Position.z << ")" << std::endl;
            }
            rightOk = false;
        }
        if(glfwGetKey(win,GLFW_KEY_RIGHT)==GLFW_RELEASE) rightOk = true;
    }

    static bool rOk=true;
    if(glfwGetKey(win,GLFW_KEY_R)==GLFW_PRESS&&rOk){
        // Only allow recording if not in playback mode
        if(!playbackMode) {
            recording=!recording;
            rOk=false;
            if(recording){
                path.clear();
                cameraPositions.clear();  // Also clear camera positions when starting new recording
                std::cout<<"[Record] ON - Press B to add positions"<<std::endl;
            } else {
                std::cout<<"[Record] recorded "<<cameraPositions.size()<<" positions"<<std::endl;
            }
        }
    }
    if(glfwGetKey(win,GLFW_KEY_R)==GLFW_RELEASE) rOk=true;

    // Add position when B is pressed in recording mode
    static bool bOk = true;
    if(recording && !playbackMode && glfwGetKey(win,GLFW_KEY_B)==GLFW_PRESS && bOk) {
        // Add to path for visualization
        path.push_back({ camera_view.m_Position, glm::quat_cast(camera_view.GetViewMatrix()) });
        
        // Add to camera positions for playback
        CameraPosition newPos;
        newPos.position = camera_view.m_Position;
        newPos.orientation = camera_view.m_Orientation;
        newPos.yaw = camera_view.yaw;
        newPos.pitch = camera_view.pitch;
        cameraPositions.push_back(newPos);
        
        currentPositionIndex = cameraPositions.size() - 1;  // Update index to the newly added position
        std::cout << "[Record] Added position " << cameraPositions.size() << " (index: " << currentPositionIndex << ")" << std::endl;
        bOk = false;
    }
    if(glfwGetKey(win,GLFW_KEY_B)==GLFW_RELEASE) bOk = true;

    static bool spOk=true;
    if(glfwGetKey(win,GLFW_KEY_SPACE)==GLFW_PRESS&&spOk){wireframe=!wireframe;glPolygonMode(GL_FRONT_AND_BACK,wireframe?GL_LINE:GL_FILL);spOk=false;}if(glfwGetKey(win,GLFW_KEY_SPACE)==GLFW_RELEASE) spOk=true;

    static bool cPickOk = true;
    if (glfwGetKey(win, GLFW_KEY_P) == GLFW_PRESS && cPickOk) {
        colorPickingMode = !colorPickingMode;
        glfwSetInputMode(win, GLFW_CURSOR, colorPickingMode ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
        cPickOk = false;
    }
    if (glfwGetKey(win, GLFW_KEY_P) == GLFW_RELEASE) cPickOk = true;

    // Add key to clear picked points
    static bool clearOk = true;
    if (glfwGetKey(win, GLFW_KEY_X) == GLFW_PRESS && clearOk) {
        pickedPoints.clear();
        clearOk = false;
    }
    if (glfwGetKey(win, GLFW_KEY_X) == GLFW_RELEASE) clearOk = true;

    static bool calculateOk = true;
    if (glfwGetKey(win, GLFW_KEY_C) == GLFW_PRESS && calculateOk) {
        if (pickedPoints.size() >= 4) {
            std::cout << "\n=== CAMERA POSE ESTIMATION ===" << std::endl;
            std::cout << "Calculating camera position with " << pickedPoints.size() << " points..." << std::endl;
            
            // Prepare data for EPNP solver
            std::vector<glm::vec3> points3D;
            std::vector<glm::vec2> points2D;
            
            // Use all picked points for EPNP
            for (const auto& point : pickedPoints) {
                points3D.push_back(point.worldPosition);
                points2D.push_back(point.mousePosition);
            }
            
            // Calculate focal length based on FOV
            float fov = glm::radians(camera_view.Zoom);
            float focalLength = 1.0f / tan(fov / 2.0f);
            float aspectRatio = (float)SCR_WIDTH / SCR_HEIGHT;
            
            // Test projection with actual camera position for validation
            std::cout << "Testing with actual camera position..." << std::endl;
            
            // Create a test solution using the actual camera position and orientation
            P3PSolver::Solution testSolution;
            testSolution.position = camera_view.m_Position;
            
            // Convert camera orientation to quaternion using yaw and pitch directly
            float yawRad = glm::radians(camera_view.yaw);
            float pitchRad = glm::radians(camera_view.pitch);
            
            // Create quaternion from yaw and pitch
            glm::quat yawQuat = glm::angleAxis(yawRad, glm::vec3(0.0f, 1.0f, 0.0f));
            glm::quat pitchQuat = glm::angleAxis(pitchRad, glm::vec3(1.0f, 0.0f, 0.0f));
            testSolution.rotation = yawQuat * pitchQuat;
            
            // Test projection with actual camera (first 3 points)
            float totalError = 0.0f;
            for (size_t i = 0; i < std::min(points3D.size(), size_t(3)); ++i) {
                glm::vec2 projected = P3PSolver::ProjectPoint(points3D[i], testSolution.position, testSolution.rotation, focalLength, aspectRatio);
                glm::vec2 original = glm::vec2(
                    (points2D[i].x + 1.0f) * 0.5f * (SCR_WIDTH/2),
                    (1.0f - points2D[i].y) * 0.5f * SCR_HEIGHT
                );
                glm::vec2 diff = projected - original;
                float error = glm::length(diff);
                totalError += error;
            }
            std::cout << "Actual camera validation error: " << (totalError / 3.0f) << " pixels" << std::endl;
            
            // Solve using EPNP
            auto solutions = P3PSolver::SolveEPNP(points3D, points2D, focalLength, aspectRatio);
            
            if (!solutions.empty()) {
                const auto& solution = solutions[0];  // EPNP typically returns one solution
                
                // Store calculated position in the new camera
                camera_calculated.m_Position = solution.position;
                
                // Convert quaternion to camera orientation
                glm::mat4 rotationMatrix = glm::mat4_cast(solution.rotation);
                
                // Use OpenGL style forward vector (Z-backward)
                glm::vec3 forward = glm::normalize(glm::vec3(rotationMatrix * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f)));
                camera_calculated.m_Orientation = forward;
                
                // Calculate yaw and pitch from the forward vector
                camera_calculated.yaw = glm::degrees(atan2(forward.x, forward.z));
                camera_calculated.pitch = glm::degrees(asin(forward.y));
                
                camera_calculated.UpdateView();
                
                // Enable showing calculated view
                showCalculatedView = true;
                std::cout << "Calculated view enabled. Camera position: " 
                         << camera_calculated.m_Position.x << ", "
                         << camera_calculated.m_Position.y << ", "
                         << camera_calculated.m_Position.z << std::endl;
            } else {
                std::cout << "No valid EPNP solution found" << std::endl;
            }
        } else {
            std::cout << "Need at least 4 picked points for EPNP" << std::endl;
        }
        calculateOk = false;
    }
    if (glfwGetKey(win, GLFW_KEY_C) == GLFW_RELEASE) calculateOk = true;

    static bool qOk = true;
    if (glfwGetKey(win, GLFW_KEY_Q) == GLFW_PRESS && qOk) {
        // Reset cameras to original positions
        camera_view = Camera(
            glm::vec3(0.0f, 0.0f, 0.0f), 
            glm::vec3(0.f,1.f,0.f), 
            -135.f, 
            -20.f
        );
        camera_calculated = Camera(
            glm::vec3(0.0f, 0.0f, 0.0f), 
            glm::vec3(0.f,1.f,0.f), 
            -135.f, 
            -20.f
        );
        
        // Clear picked points
        pickedPoints.clear();
        
        // Disable calculated view
        showCalculatedView = false;
        
        // Disable color picking mode if active
        if (colorPickingMode) {
            colorPickingMode = false;
            glfwSetInputMode(win, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        }
        
        std::cout << "Reset complete - Ready for new calculations" << std::endl;
        qOk = false;
    }
    if (glfwGetKey(win, GLFW_KEY_Q) == GLFW_RELEASE) qOk = true;
}

void mouse_callback(GLFWwindow* win, double xpos, double ypos) {
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }
    
    if (!colorPickingMode) {  // Only process camera movement when not in picking mode
        float xoff = float(xpos - lastX), yoff = float(lastY - ypos);
        lastX = xpos;
        lastY = ypos;
        //std::cout << xpos << ", " << ypos << "Calculated x,y mouse coord\n";
        activeCam->ProcessMouseMovement(xoff, yoff);
    }
}

void scroll_callback(GLFWwindow* win,double xoff,double yoff){
    activeCam->ProcessMouseScroll(float(yoff));
}

void framebuffer_size_callback(GLFWwindow* win,int w,int h){
    glViewport(0,0,w,h);
}

void InitializePickingFramebuffer() {
    // Create and bind the framebuffer
    glGenFramebuffers(1, &pickingFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, pickingFBO);

    // Create the texture for color picking
    glGenTextures(1, &pickingTexture);
    glBindTexture(GL_TEXTURE_2D, pickingTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pickingTexture, 0);

    // Create and attach depth buffer
    glGenRenderbuffers(1, &pickingDepthBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, pickingDepthBuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, SCR_WIDTH, SCR_HEIGHT);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, pickingDepthBuffer);

    // Check if framebuffer is complete
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer is not complete!" << std::endl;
    }

    // Unbind the framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

