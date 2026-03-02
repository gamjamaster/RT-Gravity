#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>
#include <memory>
#include <string>
#include "shader.h"
#include "camera.h"
#include "physics.h"

// ---- Post-process FBO wrapper ------------------------------------------------
struct FBO {
    GLuint fbo = 0, tex = 0, rbo = 0;
    int w = 0, h = 0;
    void create(int width, int height, bool floatFormat = true);
    void resize(int width, int height);
    void destroy();
    void bind()   const { glBindFramebuffer(GL_FRAMEBUFFER, fbo); }
    void bindTex(GLuint unit) const {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, tex);
    }
    static void bindDefault() { glBindFramebuffer(GL_FRAMEBUFFER, 0); }
};

// ---- Post-process settings (driven by ImGui) ---------------------------------
struct PostFX {
    bool  enableBloom     = true;
    float bloomThreshold  = 0.6f;
    float bloomStrength   = 1.2f;
    int   bloomPasses     = 5;
    float exposure        = 1.4f;
    bool  enableMotionBlur= true;
    float motionBlurAlpha = 0.82f;
    float vignette        = 0.45f;
    float chrAberration   = 0.4f;
};

// ---- Renderer -----------------------------------------------------------------
class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    // Call once after OpenGL context is ready
    bool init(int width, int height, const std::string& shaderDir);

    // Resize FBOs when window changes
    void resize(int width, int height);

    // Upload particle data to GPU and draw everything
    void render(const std::vector<Particle>& particles,
                const Camera& camera,
                const PostFX& fx);

    // Statistics
    int  particleCount() const { return m_particleCount; }
    float fps()          const { return m_fps; }
    void  tickFps();

private:
    // --- Particle GPU resources ---
    GLuint m_vao = 0, m_vbo = 0;
    int    m_particleCapacity = 0;
    int    m_particleCount    = 0;

    // --- Shaders ---
    Shader m_particleShader;
    Shader m_screenShader;       // fullscreen quad passthrough → composite
    Shader m_bloomBrightShader;
    Shader m_bloomBlurShader;
    Shader m_motionBlurShader;

    // --- FBOs ---
    FBO    m_sceneFBO;           // HDR scene render target
    FBO    m_motionFBO;          // motion blur accumulation
    FBO    m_bloomBrightFBO;     // bright pass
    FBO    m_bloomPingFBO;       // bloom blur ping-pong
    FBO    m_bloomPongFBO;

    // --- Screen quad ---
    GLuint m_quadVAO = 0, m_quadVBO = 0;

    // --- Diagnostics ---
    float  m_fps = 0.f;
    float  m_fpsAccum = 0.f;
    int    m_fpsFrames = 0;
    float  m_lastTime  = 0.f;

    int    m_w = 0, m_h = 0;
    std::string m_shaderDir;

    void setupParticleVAO();
    void setupScreenQuad();
    void bloomPass(const PostFX& fx);
};
