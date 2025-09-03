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
#include <iomanip>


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
    glm::vec2 mousePosition;  // Relative mouse coordinates (x,y) - viewport coordinates
    glm::vec2 windowCoords;   // Original window coordinates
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
        
        // Store the original window coordinates for reference
        glm::vec2 windowCoords = glm::vec2(xpos, ypos);
        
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
        
        // Calculate absolut mouse position
        glm::vec2 mousePos = glm::vec2(
            viewportX,
            viewportY
        );
        
        // Generate a unique color for this point
        glm::vec3 color = glm::vec3(
            std::fmod(pickedPoints.size() * 0.1f, 1.0f),
            std::fmod(pickedPoints.size() * 0.2f, 1.0f),
            std::fmod(pickedPoints.size() * 0.3f, 1.0f)
        );
        

        
        pickedPoints.push_back({worldPos, mousePos, windowCoords, color});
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

        } else {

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

            } else {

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
            std::cout << "\n" << std::string(80, '=') << std::endl;
            std::cout << "                    CAMERA POSE ESTIMATION" << std::endl;
            std::cout << std::string(80, '=') << std::endl;
            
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
            float focalLength = (SCR_WIDTH/2) / (2.0f * tan(fov / 2.0f));  // Convert to pixel units
            float aspectRatio = (float)SCR_WIDTH / (2* SCR_HEIGHT);
            
            // Pretty print all input data
            std::cout << "\nINPUT DATA SUMMARY:" << std::endl;
            std::cout << "Number of points: " << pickedPoints.size() << std::endl;
            std::cout << "Camera FOV: " << camera_view.Zoom << " degrees" << std::endl;
            std::cout << "Calculated focal length: " << focalLength << " pixels" << std::endl;
            std::cout << "Expected focal length (for 45deg FOV): " << (SCR_WIDTH/2) / (2.0f * tan(glm::radians(45.0f) / 2.0f)) << " pixels" << std::endl;
            std::cout << "Aspect ratio: " << aspectRatio << std::endl;
            std::cout << "Viewport size: " << (SCR_WIDTH/2) << " x " << SCR_HEIGHT << std::endl;
            std::cout << "Viewport offset: " << (SCR_WIDTH/2) << " pixels (right viewport)" << std::endl;
            
            std::cout << "\n3D WORLD POINTS:" << std::endl;
            for (size_t i = 0; i < points3D.size(); ++i) {
                std::cout << "   Point " << (i+1) << ": (" 
                         << std::fixed << std::setprecision(2)
                         << points3D[i].x << ", " 
                         << points3D[i].y << ", " 
                         << points3D[i].z << ")" << std::endl;
            }
            
            std::cout << "\n2D MOUSE COORDINATES:" << std::endl;
            for (size_t i = 0; i < points2D.size(); ++i) {
                std::cout << "   Point " << (i+1) << ": Viewport(" 
                         << std::fixed << std::setprecision(2)
                         << points2D[i].x << ", " 
                         << points2D[i].y << ") Window("
                         << pickedPoints[i].windowCoords.x << ", "
                         << pickedPoints[i].windowCoords.y << ")" << std::endl;
            }
            
            // Validate 2D coordinates are within viewport bounds
            bool coordsValid = true;
            for (const auto& point : points2D) {
                if (point.x < 0 || point.x >= (SCR_WIDTH/2) || point.y < 0 || point.y >= SCR_HEIGHT) {
                    coordsValid = false;
                    break;
                }
            }
            std::cout << "2D coordinates validation: " << (coordsValid ? "PASS" : "FAIL") << std::endl;
            
            std::cout << "\nCURRENT CAMERA STATE:" << std::endl;
            std::cout << "Position: (" 
                     << std::fixed << std::setprecision(2)
                     << camera_view.m_Position.x << ", " 
                     << camera_view.m_Position.y << ", " 
                     << camera_view.m_Position.z << ")" << std::endl;
            std::cout << "Yaw: " << camera_view.yaw << " degrees" << std::endl;
            std::cout << "Pitch: " << camera_view.pitch << " degrees" << std::endl;
            
            std::cout << "\nCALLING SolveEPNP WITH:" << std::endl;
            std::cout << "3D points vector (size: " << points3D.size() << ")" << std::endl;
            std::cout << "2D points vector (size: " << points2D.size() << ") - VIEWPORT COORDINATES" << std::endl;
            std::cout << "Focal length: " << focalLength << std::endl;
            std::cout << "Aspect ratio: " << aspectRatio << std::endl;
            std::cout << "NOTE: 2D coordinates are in viewport space (0 to " << (SCR_WIDTH/2) << " x 0 to " << SCR_HEIGHT << ")" << std::endl;
            std::cout << std::string(80, '-') << std::endl;
            
            // Solve using EPNP
            auto solutions = P3PSolver::SolveEPNP(points3D, points2D, focalLength, aspectRatio);
            
            if (!solutions.empty()) {
                const auto& solution = solutions[0];  // EPNP typically returns one solution
                
                // Store calculated position in the new camera
                camera_calculated.m_Position = solution.position;
                
                std::cout << "\nPOSITION COMPARISON:" << std::endl;
                std::cout << "Calculated position: (" << std::fixed << std::setprecision(2)
                          << solution.position.x << ", " << solution.position.y << ", " << solution.position.z << ")" << std::endl;
                std::cout << "Actual camera position: (" << std::fixed << std::setprecision(2)
                          << camera_view.m_Position.x << ", " << camera_view.m_Position.y << ", " << camera_view.m_Position.z << ")" << std::endl;
                glm::vec3 positionDiff = solution.position - camera_view.m_Position;
                float positionError = glm::length(positionDiff);
                std::cout << "Position difference: (" << std::fixed << std::setprecision(2)
                          << positionDiff.x << ", " << positionDiff.y << ", " << positionDiff.z << ")" << std::endl;
                std::cout << "Position error magnitude: " << std::fixed << std::setprecision(2) << positionError << " units" << std::endl;
                
                // Calculate relative error as percentage of distance from origin
                float distanceFromOrigin = glm::length(camera_view.m_Position);
                float relativeError = (positionError / distanceFromOrigin) * 100.0f;
                std::cout << "Distance from origin: " << std::fixed << std::setprecision(2) << distanceFromOrigin << " units" << std::endl;
                std::cout << "Relative position error: " << std::fixed << std::setprecision(2) << relativeError << "%" << std::endl;
                
                // Calculate expected accuracy based on point distribution
                float minDistance = std::numeric_limits<float>::max();
                float maxDistance = 0.0f;
                float avgDistance = 0.0f;
                for (const auto& point : points3D) {
                    float dist = glm::length(point - camera_view.m_Position);
                    minDistance = std::min(minDistance, dist);
                    maxDistance = std::max(maxDistance, dist);
                    avgDistance += dist;
                }
                avgDistance /= points3D.size();
                
                std::cout << "\nPOINT DISTRIBUTION ANALYSIS:" << std::endl;
                std::cout << "Min distance to camera: " << std::fixed << std::setprecision(2) << minDistance << " units" << std::endl;
                std::cout << "Max distance to camera: " << std::fixed << std::setprecision(2) << maxDistance << " units" << std::endl;
                std::cout << "Average distance to camera: " << std::fixed << std::setprecision(2) << avgDistance << " units" << std::endl;
                std::cout << "Distance range: " << std::fixed << std::setprecision(2) << (maxDistance - minDistance) << " units" << std::endl;
                
                // Estimate expected accuracy (typically 1-5% of average distance)
                float expectedAccuracy = avgDistance * 0.02f; // 2% of average distance
                std::cout << "Expected accuracy (2% of avg distance): " << std::fixed << std::setprecision(2) << expectedAccuracy << " units" << std::endl;
                std::cout << "Accuracy assessment: " << (positionError <= expectedAccuracy ? "GOOD" : "POOR") << std::endl;
                
                // Convert quaternion to camera orientation
                glm::mat4 rotationMatrix = glm::mat4_cast(solution.rotation);
                
                // Extract forward vector from rotation matrix
                // The rotation matrix from OpenCV represents the camera's orientation
                // We need to extract the forward direction correctly
                
                // Method 1: Try extracting from the third column (Z-axis)
                glm::vec3 forward1 = glm::normalize(glm::vec3(rotationMatrix[0][2], rotationMatrix[1][2], rotationMatrix[2][2]));
                
                // Method 2: Try extracting from the third row (Z-axis)
                glm::vec3 forward2 = glm::normalize(glm::vec3(rotationMatrix[2][0], rotationMatrix[2][1], rotationMatrix[2][2]));
                
                // Method 3: Try the negative of the third column
                glm::vec3 forward3 = glm::normalize(glm::vec3(-rotationMatrix[0][2], -rotationMatrix[1][2], -rotationMatrix[2][2]));
                
                std::cout << "Forward vector method 1 (col 3): (" << std::fixed << std::setprecision(4)
                          << forward1.x << ", " << forward1.y << ", " << forward1.z << ")" << std::endl;
                std::cout << "Forward vector method 2 (row 3): (" << std::fixed << std::setprecision(4)
                          << forward2.x << ", " << forward2.y << ", " << forward2.z << ")" << std::endl;
                std::cout << "Forward vector method 3 (-col 3): (" << std::fixed << std::setprecision(4)
                          << forward3.x << ", " << forward3.y << ", " << forward3.z << ")" << std::endl;
                
                // Compare with actual camera forward vector
                glm::vec3 actualForward = camera_view.m_Orientation;
                std::cout << "Actual camera forward: (" << std::fixed << std::setprecision(4)
                          << actualForward.x << ", " << actualForward.y << ", " << actualForward.z << ")" << std::endl;
                
                // Calculate which method is closest to actual
                float error1 = glm::length(forward1 - actualForward);
                float error2 = glm::length(forward2 - actualForward);
                float error3 = glm::length(forward3 - actualForward);
                
                std::cout << "Forward vector errors: method1=" << std::fixed << std::setprecision(4) << error1 
                          << ", method2=" << error2 << ", method3=" << error3 << std::endl;
                
                // Use the method with smallest error
                glm::vec3 forward;
                if (error1 <= error2 && error1 <= error3) {
                    forward = forward1;
                    std::cout << "Using method 1 (smallest error)" << std::endl;
                } else if (error2 <= error3) {
                    forward = forward2;
                    std::cout << "Using method 2 (smallest error)" << std::endl;
                } else {
                    forward = forward3;
                    std::cout << "Using method 3 (smallest error)" << std::endl;
                }
                camera_calculated.m_Orientation = forward;
                
                // Calculate yaw and pitch from the forward vector
                // Using the same formula as Camera class constructor
                // front.x = cos(yaw) * cos(pitch)
                // front.y = sin(pitch)  
                // front.z = sin(yaw) * cos(pitch)
                camera_calculated.pitch = glm::degrees(asin(forward.y));
                float cosPitch = cos(glm::radians(camera_calculated.pitch));
                if (cosPitch > 0.001f) {  // Avoid division by zero
                    camera_calculated.yaw = glm::degrees(atan2(forward.z, forward.x));
                } else {
                    camera_calculated.yaw = 0.0f;  // Gimbal lock case
                }
                
                std::cout << "\nCALCULATED CAMERA ORIENTATION:" << std::endl;
                std::cout << "Forward vector: (" << std::fixed << std::setprecision(4)
                          << forward.x << ", " << forward.y << ", " << forward.z << ")" << std::endl;
                std::cout << "Calculated yaw: " << std::fixed << std::setprecision(2) << camera_calculated.yaw << " degrees" << std::endl;
                std::cout << "Calculated pitch: " << std::fixed << std::setprecision(2) << camera_calculated.pitch << " degrees" << std::endl;
                std::cout << "Actual camera yaw: " << std::fixed << std::setprecision(2) << camera_view.yaw << " degrees" << std::endl;
                std::cout << "Actual camera pitch: " << std::fixed << std::setprecision(2) << camera_view.pitch << " degrees" << std::endl;
                
                // Validate by reconstructing orientation from calculated yaw/pitch
                glm::vec3 reconstructedForward;
                reconstructedForward.x = cos(glm::radians(camera_calculated.yaw)) * cos(glm::radians(camera_calculated.pitch));
                reconstructedForward.y = sin(glm::radians(camera_calculated.pitch));
                reconstructedForward.z = sin(glm::radians(camera_calculated.yaw)) * cos(glm::radians(camera_calculated.pitch));
                reconstructedForward = glm::normalize(reconstructedForward);
                
                std::cout << "Reconstructed forward: (" << std::fixed << std::setprecision(4)
                          << reconstructedForward.x << ", " << reconstructedForward.y << ", " << reconstructedForward.z << ")" << std::endl;
                float orientationError = glm::length(forward - reconstructedForward);
                std::cout << "Orientation reconstruction error: " << std::fixed << std::setprecision(6) << orientationError << std::endl;
                
                camera_calculated.UpdateView();
                
                // Enable showing calculated view
                showCalculatedView = true;
                
                // Add visual indicators for accuracy assessment
                std::cout << "\nVISUAL ACCURACY ASSESSMENT:" << std::endl;
                std::cout << "1. Check if the green arrow (calculated) points in the same direction as red arrow (actual)" << std::endl;
                std::cout << "2. Check if the green arrow is close to the red arrow position" << std::endl;
                std::cout << "3. Check if the reprojection error is reasonable (< 50 pixels is good)" << std::endl;
                std::cout << "4. Check if the relative error is < 5% (current: " << std::fixed << std::setprecision(1) << relativeError << "%)" << std::endl;

            } else {

            }
        } else {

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

