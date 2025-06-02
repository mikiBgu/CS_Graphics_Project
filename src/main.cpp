// ------------------------------ main.cpp ---------------------------------
// Stage A – dual‑viewport navigation with recording & screenshots.
// Single shader (basic.shader) with 'mode' uniform: 0=terrain,1=flat-color.
// ----------------------------------------------------------------------------
#define GLM_ENABLE_EXPERIMENTAL // enable GLM experimental features
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stb/stb_image_write.h>
#include <glm/gtx/quaternion.hpp>   


#include "Shader.h"
#include "Camera.h"
#include "Dem.h"

#include <iostream>
#include <vector>
#include <filesystem>
#include <sstream>
#include <iomanip>

static const unsigned int SCR_WIDTH = 1280;
static const unsigned int SCR_HEIGHT = 720;
float deltaTime = 0.0f, lastFrame = 0.0f;

Camera camera_view(
    glm::vec3(100.f,300.f,400.f), glm::vec3(0.f,1.f,0.f), -135.f, -20.f);
Camera camera_global(
    glm::vec3(100.f,300.f,400.f), glm::vec3(0.f,1.f,0.f), -135.f, -20.f);
Camera* activeCam = &camera_view;

struct Pose { glm::vec3 pos; glm::quat rot; };
std::vector<Pose> path;
bool recording = false;
// ────────────── BOOK-MARK & PLAYBACK ──────────────
struct Bookmark {
    glm::vec3 pos;
    float yaw;
    float pitch;
};
float bookmarkScale = 10.0f;   // tweak in one place
std::vector<Bookmark> views;
bool playbackMode = false;
int  viewIdx      = 0;

bool firstMouse = true;
double lastX=SCR_WIDTH*0.5, lastY=SCR_HEIGHT*0.5;
unsigned int screenshotId=0;
bool wireframe=false;
int displayGray=0;

// prototypes
void processInput(GLFWwindow*);
void mouse_callback(GLFWwindow*,double,double);
void scroll_callback(GLFWwindow*,double,double);
void framebuffer_size_callback(GLFWwindow*,int,int);
void SaveScreenshot(int width, int height, bool rightOnly = false);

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
    glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){ std::cerr<<"GLAD init failed"<<std::endl; return -1; }
    glEnable(GL_DEPTH_TEST);

    // resources
    Shader shader("res/shaders/basic.shader");
    Dem terrain("res/dems/iceland_heightmap.png");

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

    // ────────── ARROW VAO/VBO (shaft + cone) ──────────
    GLuint arrowVAO, arrowVBO;
    {
        std::vector<glm::vec3> pts = {
            {0,0,0},  {0,0,1},                 // shaft  (line strip)
            {0, 0.05f,1}, {0,-0.05f,1}, {0.15f,0,1.3f}   // cone   (triangles)
        };
        glGenVertexArrays(1,&arrowVAO);
        glGenBuffers(1,&arrowVBO);
        glBindVertexArray(arrowVAO);
        glBindBuffer(GL_ARRAY_BUFFER, arrowVBO);
        glBufferData(GL_ARRAY_BUFFER,
                    pts.size()*sizeof(glm::vec3), pts.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,0,(void*)0);
        glBindVertexArray(0);
    }

    std::cout<<"Controls: Tab,WASD+,.:,R,P,Space,Esc"<<std::endl;

    while(!glfwWindowShouldClose(window)){
        float now = (float)glfwGetTime();
        deltaTime = now - lastFrame;
        lastFrame = now;
        processInput(window);
        glClearColor(0.1f,0.1f,0.1f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

        // -------- LEFT: GLOBAL VIEW --------
        glViewport(0,0,SCR_WIDTH/2,SCR_HEIGHT);
        shader.Bind();
        // TERRAIN PASS
        shader.SetUniform1i("mode", 0);
        shader.SetUniform1i("displayGrayscale", displayGray);
        glm::mat4 projL = glm::perspective(glm::radians(camera_global.Zoom), (float)SCR_WIDTH/2 / SCR_HEIGHT, 0.1f, 10000.f);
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
        
        // GLOBAL CAMERA CUBE PASS (LEFT VIEW)
        shader.Bind();
        shader.SetUniform1i("mode",1);
        shader.SetUniform4f("u_Color", glm::vec4(0,0,0,1));
        // place cube slightly behind the camera for visibility
        glm::vec3 gOffset = -camera_global.m_Orientation * 10.0f;
        glm::mat4 modelG = glm::translate(glm::mat4(1.0f), camera_global.m_Position + gOffset) * glm::scale(glm::mat4(1.0f), glm::vec3(1.0f));
        shader.SetUniformMat4f("u_MVP", projL * viewL * modelG);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES,0,36);

        // VIEW CAMERA CUBE PASS (LEFT VIEW)
        shader.Bind();
        shader.SetUniform1i("mode",1);
        shader.SetUniform4f("u_Color", glm::vec4(1,0,0,1));
        glm::vec3 vOffsetL = -camera_view.m_Orientation * 10.0f;
        glm::mat4 modelV_L = glm::translate(glm::mat4(1.0f), camera_view.m_Position + vOffsetL)
                          * glm::scale(glm::mat4(1.0f), glm::vec3(1.0f));
        shader.SetUniformMat4f("u_MVP", projL * viewL * modelV_L);
        glDrawArrays(GL_TRIANGLES,0,36);

        // -------- RIGHT: FIRST-PERSON VIEW --------
        glViewport(SCR_WIDTH/2,0,SCR_WIDTH/2,SCR_HEIGHT);
        shader.Bind();
        // TERRAIN PASS
        shader.SetUniform1i("mode",0);
        shader.SetUniform1i("displayGrayscale", displayGray);
        glm::mat4 projR = glm::perspective(glm::radians(camera_view.Zoom), (float)SCR_WIDTH/2 / SCR_HEIGHT, 0.1f, 10000.f);
        glm::mat4 viewR = camera_view.GetViewMatrix();
        shader.SetUniformMat4f("u_MVP", projR * viewR);
        terrain.Draw(shader);

        // VIEW CAMERA CUBE PASS
        shader.Bind();
        shader.SetUniform1i("mode",1);
        shader.SetUniform4f("u_Color", glm::vec4(1,0,0,1));
        glm::vec3 Offset = -camera_view.m_Orientation * 10.0f;
        glm::mat4 modelV = glm::translate(glm::mat4(1.0f), camera_view.m_Position + Offset) * glm::scale(glm::mat4(1.0f), glm::vec3(1.0f));
        shader.SetUniformMat4f("u_MVP", projR * viewR * modelV);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES,0,36);

        glfwSwapBuffers(window);
        glfwPollEvents();

        if(recording) path.push_back({ camera_view.m_Position, glm::quat_cast(camera_view.GetViewMatrix()) });
    //  ── draw red arrows for every bookmark ──
    if (!views.empty())
    {
        glDisable(GL_DEPTH_TEST);
        shader.Bind();
        shader.SetUniform1i("mode",1);
        shader.SetUniform4f("u_Color", glm::vec4(1,0,0,1));   // bright red

        for (const auto& bk : views)
        {
            glm::vec3 fwd;
            fwd.x =  cos(glm::radians(bk.yaw)) * cos(glm::radians(bk.pitch));
            fwd.y =  sin(glm::radians(bk.pitch));
            fwd.z =  sin(glm::radians(bk.yaw)) * cos(glm::radians(bk.pitch));

            glm::mat4 model =
                glm::translate(glm::mat4(1), bk.pos + glm::vec3(0,40,0))
                * glm::mat4_cast(glm::rotation(glm::vec3(0,0,1), fwd))
                * glm::scale(glm::mat4(1), glm::vec3(1,1,80));

            shader.SetUniformMat4f("u_MVP", projL * viewL * model);
            glBindVertexArray(arrowVAO);
            glDrawArrays(GL_LINE_STRIP, 0, 2);   // shaft
            glDrawArrays(GL_TRIANGLES,  2, 3);   // cone
        }
        glEnable(GL_DEPTH_TEST);
    }

        // ── playback mode: warp camera to next bookmark ──
        if (playbackMode && !views.empty()) {
            camera_view.m_Position = views[viewIdx].pos;
            camera_view.yaw   = views[viewIdx].yaw;
            camera_view.pitch = views[viewIdx].pitch;
            camera_view.UpdateView();
        }


    }

    glDeleteVertexArrays(1,&vao);
    glDeleteBuffers(1,&vbo);
    glfwTerminate();
    return 0;
}

// ... (callbacks unchanged) ...


void processInput(GLFWwindow* win){
    
 if (glfwGetKey(win, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(win, true);

    /* ───────────────────────────────
       1.  Guard against WASD / TAB while in playback
       ─────────────────────────────── */
    if (playbackMode) {
        activeCam = &camera_view;          // force FP cam
    } else {
        /* TAB  – swap cameras (only when *not* in playback) */
        static bool tabOk = true;
        if (glfwGetKey(win, GLFW_KEY_TAB) == GLFW_PRESS && tabOk) {
            activeCam = (activeCam == &camera_view ? &camera_global : &camera_view);
            tabOk = false;
        }
        if (glfwGetKey(win, GLFW_KEY_TAB) == GLFW_RELEASE) tabOk = true;

        /* WASD  – move whichever cam is active */
        if (glfwGetKey(win, GLFW_KEY_W) == GLFW_PRESS) activeCam->ProcessKeyboard(FORWARD,  deltaTime);
        if (glfwGetKey(win, GLFW_KEY_S) == GLFW_PRESS) activeCam->ProcessKeyboard(BACKWARD, deltaTime);
        if (glfwGetKey(win, GLFW_KEY_A) == GLFW_PRESS) activeCam->ProcessKeyboard(LEFT,     deltaTime);
        if (glfwGetKey(win, GLFW_KEY_D) == GLFW_PRESS) activeCam->ProcessKeyboard(RIGHT,    deltaTime);
    }

    static bool rOk=true;
    if(glfwGetKey(win,GLFW_KEY_R)==GLFW_PRESS&&rOk){recording=!recording;rOk=false;if(recording){path.clear();std::cout<<"[Record] ON\n";}else std::cout<<"[Record] recorded "<<path.size()<<" poses\n";}
    if(glfwGetKey(win,GLFW_KEY_R)==GLFW_RELEASE) rOk=true;

    static bool pOk = true;
    if (glfwGetKey(win, GLFW_KEY_P) == GLFW_PRESS && pOk) {
        int w, h;
        glfwGetFramebufferSize(win, &w, &h);           // robust to window resize
        SaveScreenshot(w, h, true);                    // right-view only
        pOk = false;
    }
    if (glfwGetKey(win, GLFW_KEY_P) == GLFW_RELEASE) pOk = true;
    static bool bOk = true;
    if (glfwGetKey(win, GLFW_KEY_B) == GLFW_PRESS && bOk) {
        views.push_back({ camera_view.m_Position,
                        camera_view.yaw,
                        camera_view.pitch });

        int w, h;                             // one-shot screenshot of right pane
        glfwGetFramebufferSize(win, &w, &h);
        SaveScreenshot(w, h, /*rightOnly=*/true);

        std::cout << "[Bookmark] #" << views.size() << " saved\n";
        bOk = false;
}
if (glfwGetKey(win, GLFW_KEY_B) == GLFW_RELEASE) bOk = true;

    static bool spOk=true;
    if(glfwGetKey(win,GLFW_KEY_SPACE)==GLFW_PRESS&&spOk){wireframe=!wireframe;glPolygonMode(GL_FRONT_AND_BACK,wireframe?GL_LINE:GL_FILL);spOk=false;}if(glfwGetKey(win,GLFW_KEY_SPACE)==GLFW_RELEASE) spOk=true;
    // ---- Shift+R  = toggle playback mode ----
static bool srOk = true;
if (glfwGetKey(win, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS &&
        glfwGetKey(win, GLFW_KEY_R)          == GLFW_PRESS && srOk)
    {
        if (!views.empty())                   // only if we have bookmarks
        {
            playbackMode = !playbackMode;
            viewIdx = 0;                      // start at first bookmark
            camera_view.m_Position = views[0].pos;
            camera_view.yaw   = views[0].yaw;
            camera_view.pitch = views[0].pitch;
            camera_view.UpdateView();         // <─ existing public helper
        }
        std::cout << "[Playback] " << (playbackMode ? "ON" : "OFF") << '\n';
        srOk = false;
    }
    if (glfwGetKey(win, GLFW_KEY_R) == GLFW_RELEASE ||
        glfwGetKey(win, GLFW_KEY_LEFT_SHIFT) == GLFW_RELEASE) srOk = true;
    // ---- playback navigation ----
    if (playbackMode && !views.empty()) {
        static bool leftOk = true, rightOk = true;

        if (glfwGetKey(win, GLFW_KEY_LEFT) == GLFW_PRESS && leftOk) {
            viewIdx = (viewIdx == 0) ? 0 : viewIdx - 1;
            leftOk = false;
        }
        if (glfwGetKey(win, GLFW_KEY_RIGHT) == GLFW_PRESS && rightOk) {
            viewIdx = (viewIdx == (int)views.size() - 1) ? viewIdx : viewIdx + 1;
            rightOk = false;
        }
        if (glfwGetKey(win, GLFW_KEY_LEFT)  == GLFW_RELEASE) leftOk  = true;
        if (glfwGetKey(win, GLFW_KEY_RIGHT) == GLFW_RELEASE) rightOk = true;

        // warp the view camera immediately
        camera_view.m_Position = views[viewIdx].pos;
        camera_view.yaw   = views[viewIdx].yaw;
        camera_view.pitch = views[viewIdx].pitch;
        camera_view.UpdateView();
}


}

void mouse_callback(GLFWwindow* win,double xpos,double ypos){
    if(firstMouse){lastX=xpos;lastY=ypos;firstMouse=false;}
    float xoff=float(xpos-lastX), yoff=float(lastY-ypos);
    lastX=xpos; lastY=ypos;
    activeCam->ProcessMouseMovement(xoff,yoff);
}

void scroll_callback(GLFWwindow* win,double xoff,double yoff){
    activeCam->ProcessMouseScroll(float(yoff));
}

void framebuffer_size_callback(GLFWwindow* win,int w,int h){
    glViewport(0,0,w,h);
}

void SaveScreenshot(int winW, int winH, bool rightOnly)
{
    // pick rectangle
    int x = rightOnly ?  winW / 2 : 0;
    int w = rightOnly ?  winW / 2 : winW;
    int y = 0, h = winH;

    std::filesystem::create_directory("screenshots");
    static unsigned int screenshotId = 0;          // local to this TU
    std::ostringstream oss;
    oss << "screenshots/screenshot_"
        << std::setw(3) << std::setfill('0') << screenshotId++
        << ".png";
    std::string fn = oss.str();

    std::vector<unsigned char> px(w * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_FRONT);
    glReadPixels(x, y, w, h, GL_RGB, GL_UNSIGNED_BYTE, px.data());

    /* vertical flip */
    for (int row = 0; row < h / 2; ++row)
        for (int col = 0; col < w * 3; ++col)
            std::swap(px[row * w * 3 + col], px[(h - 1 - row) * w * 3 + col]);

    if (stbi_write_png(fn.c_str(), w, h, 3, px.data(), w * 3))
        std::cout << "[Screenshot] saved " << fn << '\n';
    else
        std::cerr << "[Screenshot] failed " << fn << '\n';
}

