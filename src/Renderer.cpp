#include "Renderer.h"


// External static mesh cache
extern StaticMeshCache g_meshCache;

void Renderer::initializeOpenGL() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void Renderer::initializePickingFramebuffer() {
    // Create and bind the framebuffer
    glGenFramebuffers(1, &g_appState.pickingFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, g_appState.pickingFBO);

    // Create the texture for color picking
    glGenTextures(1, &g_appState.pickingTexture);
    glBindTexture(GL_TEXTURE_2D, g_appState.pickingTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_appState.pickingTexture, 0);

    // Create and attach depth buffer
    glGenRenderbuffers(1, &g_appState.pickingDepthBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, g_appState.pickingDepthBuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, g_appState.pickingDepthBuffer);

    // Check if framebuffer is complete
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer is not complete!" << std::endl;
    }

    // Unbind the framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::renderColorPickingPass(Shader& shader, const Dem& terrain) {
    // First pass: Render to picking framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, g_appState.pickingFBO);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Render right viewport only for picking
    glViewport(0, 0, Constants::SCREEN_WIDTH / 2, Constants::SCREEN_HEIGHT);
    shader.Bind();
    shader.SetUniform1i("mode", 2);  // Color picking mode
    
    glm::mat4 projR = glm::perspective(
        glm::radians(g_appState.camera_view.Zoom), 
        Constants::VIEWPORT_ASPECT_RATIO, 
        Constants::CAMERA_NEAR_PLANE, 
        Constants::CAMERA_FAR_PLANE
    );
    glm::mat4 viewR = g_appState.camera_view.GetViewMatrix();
    shader.SetUniformMat4f("u_MVP", projR * viewR);
    // Set lighting defaults (not used in mode 2 but harmless)
    shader.SetUniform3f("u_LightDir", glm::vec3(-0.3f, -1.0f, -0.2f));
    if (g_appState.lightingMode) {
        shader.SetUniform3f("u_LightColor", glm::vec3(1.0f, 0.5f, 0.33f));
    }
    else{
        shader.SetUniform3f("u_LightColor", glm::vec3(1.0f, 1.0f, 1.0f)); 
    }
    shader.SetUniform3f("u_AmbientColor", glm::vec3(0.25f, 0.25f, 0.25f));
    terrain.Draw(shader);

    // Switch back to default framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::renderLeftViewport(Shader& shader, const Dem& terrain) {
    glViewport(0, 0, Constants::SCREEN_WIDTH / 2, Constants::SCREEN_HEIGHT);
    shader.Bind();
    
    // Terrain pass
    shader.SetUniform1i("mode", 0);
    glm::mat4 projL = glm::perspective(
        glm::radians(g_appState.camera_global.Zoom), 
        Constants::VIEWPORT_ASPECT_RATIO, 
        Constants::CAMERA_NEAR_PLANE, 
        Constants::CAMERA_FAR_PLANE
    );
    glm::mat4 viewL = g_appState.camera_global.GetViewMatrix();
    glm::mat4 mvpL = projL * viewL;
    shader.SetUniformMat4f("u_MVP", mvpL);
    shader.SetUniform3f("u_LightDir", glm::vec3(-0.3f, -1.0f, -0.2f));
    if (g_appState.lightingMode) {
        shader.SetUniform3f("u_LightColor", glm::vec3(1.0f, 0.5f, 0.33f));
    }
    else{
        shader.SetUniform3f("u_LightColor", glm::vec3(1.0f, 1.0f, 1.0f)); 
    }
    shader.SetUniform3f("u_AmbientColor", glm::vec3(0.25f, 0.25f, 0.25f));
    terrain.Draw(shader);
    
    // Flight path pass
    renderFlightPath(shader, mvpL);

    // NEW: calculated (green) path
    renderCalculatedPath(shader, mvpL);

    
    // Draw picked points in left viewport
    drawPickedPoints(shader, mvpL);

    // Draw camera arrows in left viewport
    drawCameraArrows(shader, mvpL);
}

void Renderer::renderRightViewport(Shader& shader, const Dem& terrain) {
    glViewport(Constants::SCREEN_WIDTH / 2, 0, Constants::SCREEN_WIDTH / 2, Constants::SCREEN_HEIGHT);
    shader.Bind();
    
    // Choose which camera to use for the right viewport
    Camera* rightViewCamera = &g_appState.camera_view;
    if (g_appState.viewingCalculatedCamera && 
        !g_appState.calculated_cameras.empty() && 
        g_appState.currentCalculatedIndex < g_appState.calculated_cameras.size()) {
        rightViewCamera = &g_appState.calculated_cameras[g_appState.currentCalculatedIndex];
    }
    
    // Draw terrain with selected camera view
    glm::mat4 projR = glm::perspective(
        glm::radians(rightViewCamera->Zoom), 
        Constants::VIEWPORT_ASPECT_RATIO, 
        Constants::CAMERA_NEAR_PLANE, 
        Constants::CAMERA_FAR_PLANE
    );
    glm::mat4 viewR = rightViewCamera->GetViewMatrix();
    glm::mat4 mvpR = projR * viewR;
    shader.SetUniformMat4f("u_MVP", mvpR);
    shader.SetUniform1i("mode", 0);  // Normal terrain mode
    shader.SetUniform3f("u_LightDir", glm::vec3(-0.3f, -1.0f, -0.2f));
    if (g_appState.lightingMode) {
        shader.SetUniform3f("u_LightColor", glm::vec3(1.0f, 0.5f, 0.33f));
    }
    else{
        shader.SetUniform3f("u_LightColor", glm::vec3(1.0f, 1.0f, 1.0f)); 
    }
    shader.SetUniform3f("u_AmbientColor", glm::vec3(0.25f, 0.25f, 0.25f));
    terrain.Draw(shader);

    // If we're viewing calculated camera and want to show comparison, draw true camera view as overlay
    if (g_appState.viewingCalculatedCamera && g_appState.showCalculatedView) {
        // Enable blending
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        
        // Draw terrain with true camera view as overlay
        glm::mat4 viewTrue = g_appState.camera_view.GetViewMatrix();
        shader.SetUniformMat4f("u_MVP", projR * viewTrue);
        shader.SetUniform1i("mode", 0);
        shader.SetUniform4f("u_Color", glm::vec4(1.0f, 0.0f, 0.0f, 0.3f));  // Semi-transparent red
        terrain.Draw(shader);
        
        // Disable blending
        glDisable(GL_BLEND);
    }

    // Draw all picked points
    drawPickedPoints(shader, mvpR);
}

void Renderer::renderFlightPath(Shader& shader, const glm::mat4& mvp) {
    if (g_appState.flightPath.empty()) return;
    
    std::vector<glm::vec3> points;
    for (const auto& pose : g_appState.flightPath) {
        points.push_back(pose.position);
    }
    
    GLuint pathVAO, pathVBO;
    glGenVertexArrays(1, &pathVAO);
    glGenBuffers(1, &pathVBO);
    glBindVertexArray(pathVAO);
    glBindBuffer(GL_ARRAY_BUFFER, pathVBO);
    glBufferData(GL_ARRAY_BUFFER, points.size() * sizeof(glm::vec3), points.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
    
    glDisable(GL_DEPTH_TEST);
    shader.Bind();
    shader.SetUniform1i("mode", 1);
    shader.SetUniform4f("u_Color", glm::vec4(1.0f, 1.0f, 0.0f, 1.0f));
    shader.SetUniformMat4f("u_MVP", mvp);
    glDrawArrays(GL_LINE_STRIP, 0, points.size());
    glEnable(GL_DEPTH_TEST);
    
    glDeleteBuffers(1, &pathVBO);
    glDeleteVertexArrays(1, &pathVAO);
}

void Renderer::renderCalculatedPath(Shader& shader, const glm::mat4& mvp) {
    if (g_appState.calculated_cameras.size() < 2) return;

    std::vector<glm::vec3> pts;
    pts.reserve(g_appState.calculated_cameras.size());
    for (const auto& cam : g_appState.calculated_cameras) {
        pts.push_back(cam.m_Position);
    }

    GLuint vao=0, vbo=0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, pts.size()*sizeof(glm::vec3), pts.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

    shader.Bind();
    shader.SetUniformMat4f("u_MVP", mvp);
    shader.SetUniform1i("mode", 1);                      // "solid color" mode like other helpers
    shader.SetUniform4f("u_Color", {0.0f, 1.0f, 0.0f, 1.0f});  // GREEN

    glLineWidth(2.0f);
    glDrawArrays(GL_LINE_STRIP, 0, (GLsizei)pts.size());
    glLineWidth(1.0f);

    glDisableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}

void Renderer::drawPickedPoints(Shader& shader, const glm::mat4& mvp) {
    if (g_appState.pickedPoints.empty()) return;
    
    // Draw each picked point using cached sphere mesh
    glBindVertexArray(g_meshCache.sphere.vao);
    shader.Bind();
    shader.SetUniform1i("mode", 1);
    
    for (const auto& point : g_appState.pickedPoints) {
        shader.SetUniform4f("u_Color", glm::vec4(point.color, 1.0f));
        glm::mat4 model = glm::translate(glm::mat4(1.0f), point.worldPosition);
        shader.SetUniformMat4f("u_MVP", mvp * model);
        glDrawElements(GL_TRIANGLES, g_meshCache.sphere.indexCount, GL_UNSIGNED_INT, 0);
    }
}

void Renderer::drawCameraArrows(Shader& shader, const glm::mat4& mvp) {
    glBindVertexArray(g_meshCache.arrow.vao);
    shader.Bind();
    shader.SetUniform1i("mode", 1);
    
    // Draw recorded camera arrows (semi-transparent red)
    for (size_t i = 0; i < g_appState.cameraPositions.size(); ++i) {
        const CameraPosition& pos = g_appState.cameraPositions[i];
        
        // Make current recorded position slightly brighter than others
        if (g_appState.playbackMode && i == g_appState.currentPositionIndex) {
            shader.SetUniform4f("u_Color", glm::vec4(1.0f, 0.0f, 0.0f, 0.9f));  // Brighter semi-transparent red
        } else {
            shader.SetUniform4f("u_Color", glm::vec4(1.0f, 0.0f, 0.0f, 0.6f));  // Semi-transparent red
        }
        
        glm::mat4 modelRecorded = glm::translate(glm::mat4(1.0f), pos.position);
        modelRecorded = modelRecorded * glm::mat4(glm::quatLookAt(pos.orientation, glm::vec3(0.0f, 1.0f, 0.0f)));
        shader.SetUniformMat4f("u_MVP", mvp * modelRecorded);
        glDrawElements(GL_TRIANGLES, g_meshCache.arrow.indexCount, GL_UNSIGNED_INT, 0);
    }
    
    // Draw current real camera arrow (solid red)
    shader.SetUniform4f("u_Color", glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
    
    glm::mat4 modelReal = glm::translate(glm::mat4(1.0f), g_appState.camera_view.m_Position);
    modelReal = modelReal * glm::mat4(glm::quatLookAt(g_appState.camera_view.m_Orientation, glm::vec3(0.0f, 1.0f, 0.0f)));
    shader.SetUniformMat4f("u_MVP", mvp * modelReal);
    glDrawElements(GL_TRIANGLES, g_meshCache.arrow.indexCount, GL_UNSIGNED_INT, 0);
    
    // Draw all calculated camera arrows (green)
    for (size_t i = 0; i < g_appState.calculated_cameras.size(); ++i) {
        // Make current calculated camera slightly brighter
        if (i == g_appState.currentCalculatedIndex) {
            shader.SetUniform4f("u_Color", glm::vec4(0.0f, 1.0f, 0.0f, 1.0f));  // Bright green
        } else {
            shader.SetUniform4f("u_Color", glm::vec4(0.0f, 0.7f, 0.0f, 0.8f));  // Dimmed green
        }
        
        glm::mat4 modelCalc = glm::translate(glm::mat4(1.0f), g_appState.calculated_cameras[i].m_Position);
        modelCalc = modelCalc * glm::mat4(glm::quatLookAt(g_appState.calculated_cameras[i].m_Orientation, glm::vec3(0.0f, 1.0f, 0.0f)));
        shader.SetUniformMat4f("u_MVP", mvp * modelCalc);
        glDrawElements(GL_TRIANGLES, g_meshCache.arrow.indexCount, GL_UNSIGNED_INT, 0);
    }
}

void Renderer::cleanup() {
    // Clean up picking framebuffer resources
    glDeleteFramebuffers(1, &g_appState.pickingFBO);
    glDeleteTextures(1, &g_appState.pickingTexture);
    glDeleteRenderbuffers(1, &g_appState.pickingDepthBuffer);
}

void Renderer::printControls() {
    std::cout << "Controls:" << std::endl;
    std::cout << "  Tab: Switch active camera" << std::endl;
    std::cout << "  WASD: Move camera" << std::endl;
    std::cout << "  R: Toggle recording" << std::endl;
    std::cout << "  Ctrl+R: Toggle playback mode" << std::endl;
    std::cout << "  B: Add position (while recording)" << std::endl;
    // --- Part D keys ---
    std::cout << "  F: Toggle 2D Feature Matching mode" << std::endl;
    std::cout << "  I: Index current camera view (build 2D->3D feature map)" << std::endl;
    std::cout << "  K: Clear indexed feature database" << std::endl;
    std::cout << "  G: Generate comprehensive dataset (grid traversal with multiple orientations)" << std::endl;
    // On B (while recording) we also compute pose via feature matching (true vs computed).
    std::cout << "  P: Toggle point picking mode" << std::endl;
    std::cout << "  C: Calculate camera pose from picked points" << std::endl;
    std::cout << "  X: Clear picked points" << std::endl;
    std::cout << "  Q: Reset everything" << std::endl;
    std::cout << "  V: Toggle true/calculated camera view" << std::endl;
    std::cout << "  N/M: Navigate calculated cameras" << std::endl;
    std::cout << "  Space: Toggle wireframe" << std::endl;
    std::cout << "  Esc: Exit" << std::endl;
}
