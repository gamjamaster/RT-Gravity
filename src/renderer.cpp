#include "renderer.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <cstring>

// ---- FBO --------------------------------------------------------------------

void FBO::create(int width, int height, bool floatFormat) {
    w = width; h = height;
    GLenum intFmt = floatFormat ? GL_RGBA16F : GL_RGBA8;

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, intFmt, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "[FBO] Incomplete framebuffer!\n";

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void FBO::resize(int width, int height) {
    if (w == width && h == height) return;
    destroy();
    create(width, height);
}

void FBO::destroy() {
    if (fbo) { glDeleteFramebuffers(1, &fbo); fbo = 0; }
    if (tex) { glDeleteTextures(1, &tex);     tex = 0; }
    if (rbo) { glDeleteRenderbuffers(1, &rbo); rbo = 0; }
}

// ---- Renderer ---------------------------------------------------------------

Renderer::~Renderer() {
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
    if (m_quadVAO) glDeleteVertexArrays(1, &m_quadVAO);
    if (m_quadVBO) glDeleteBuffers(1, &m_quadVBO);
    m_sceneFBO.destroy();
    m_motionFBO.destroy();
    m_bloomBrightFBO.destroy();
    m_bloomPingFBO.destroy();
    m_bloomPongFBO.destroy();
}

bool Renderer::init(int width, int height, const std::string& shaderDir) {
    m_w = width; m_h = height;
    m_shaderDir = shaderDir;

    // Load shaders
    m_particleShader    = Shader(shaderDir + "/particle.vert",    shaderDir + "/particle.frag");
    m_screenShader      = Shader(shaderDir + "/screen.vert",      shaderDir + "/composite.frag");
    m_bloomBrightShader = Shader(shaderDir + "/screen.vert",      shaderDir + "/bloom_bright.frag");
    m_bloomBlurShader   = Shader(shaderDir + "/screen.vert",      shaderDir + "/bloom_blur.frag");
    m_motionBlurShader  = Shader(shaderDir + "/screen.vert",      shaderDir + "/motion_blur.frag");

    if (!m_particleShader.valid() || !m_screenShader.valid()) {
        std::cerr << "[Renderer] Shader load failed!\n";
        return false;
    }

    setupParticleVAO();
    setupScreenQuad();

    m_sceneFBO.create(width, height, true);
    m_motionFBO.create(width, height, true);
    m_bloomBrightFBO.create(width, height, true);
    m_bloomPingFBO.create(width, height, true);
    m_bloomPongFBO.create(width, height, true);

    // Clear motion FBO to black
    m_motionFBO.bind();
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    FBO::bindDefault();

    return true;
}

void Renderer::resize(int w, int h) {
    if (w == m_w && h == m_h) return;
    m_w = w; m_h = h;
    m_sceneFBO.resize(w, h);
    m_motionFBO.resize(w, h);
    m_bloomBrightFBO.resize(w, h);
    m_bloomPingFBO.resize(w, h);
    m_bloomPongFBO.resize(w, h);
}

// ---- GPU setup ---------------------------------------------------------------

void Renderer::setupParticleVAO() {
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

    // layout: vec2 pos | vec2 vel | float mass | float age
    GLsizei stride = sizeof(Particle);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(Particle, pos));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(Particle, vel));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(Particle, mass));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(Particle, age));

    glBindVertexArray(0);
}

void Renderer::setupScreenQuad() {
    float verts[] = {
        // pos (NDC)     // texcoord
        -1.f,  1.f,     0.f, 1.f,
        -1.f, -1.f,     0.f, 0.f,
         1.f, -1.f,     1.f, 0.f,

        -1.f,  1.f,     0.f, 1.f,
         1.f, -1.f,     1.f, 0.f,
         1.f,  1.f,     1.f, 1.f,
    };
    glGenVertexArrays(1, &m_quadVAO);
    glGenBuffers(1, &m_quadVBO);
    glBindVertexArray(m_quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (void*)(2*sizeof(float)));
    glBindVertexArray(0);
}

// ---- Bloom pass --------------------------------------------------------------

void Renderer::bloomPass(const PostFX& fx) {
    // 1) Extract bright regions
    m_bloomBrightFBO.bind();
    glViewport(0, 0, m_w, m_h);
    glClear(GL_COLOR_BUFFER_BIT);
    m_bloomBrightShader.bind();
    m_bloomBrightShader.setInt("uScene", 0);
    m_bloomBrightShader.setFloat("uThreshold", fx.bloomThreshold);
    m_sceneFBO.bindTex(0);
    glBindVertexArray(m_quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    // 2) Multi-pass Gaussian blur (ping-pong)
    bool horizontal = true;
    FBO* src = &m_bloomBrightFBO;
    FBO* dst = &m_bloomPingFBO;
    FBO* otherDst = &m_bloomPongFBO;

    m_bloomBlurShader.bind();
    m_bloomBlurShader.setInt("uImage", 0);

    for (int i = 0; i < fx.bloomPasses * 2; ++i) {
        dst->bind();
        glClear(GL_COLOR_BUFFER_BIT);
        m_bloomBlurShader.setBool("uHorizontal", horizontal);
        src->bindTex(0);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        std::swap(src, dst);
        std::swap(dst, otherDst);
        horizontal = !horizontal;
    }
    // After last swap, bloom result is in src
    // Store in m_bloomPingFBO for final composite
    if (src != &m_bloomPingFBO) {
        std::swap(*src, m_bloomPingFBO);
    }
}

// ---- Main render loop --------------------------------------------------------

void Renderer::render(const std::vector<Particle>& particles,
                      const Camera& camera,
                      const PostFX& fx) {
    tickFps();

    int N = (int)particles.size();
    m_particleCount = N;

    // --- Upload particle data ---
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    if (N > m_particleCapacity) {
        glBufferData(GL_ARRAY_BUFFER,
                     N * sizeof(Particle),
                     particles.data(), GL_DYNAMIC_DRAW);
        m_particleCapacity = N;
    } else if (N > 0) {
        glBufferSubData(GL_ARRAY_BUFFER, 0,
                        N * sizeof(Particle),
                        particles.data());
    }
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // --- 1. Render particles → HDR scene FBO ---
    m_sceneFBO.bind();
    glViewport(0, 0, m_w, m_h);
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);

    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);   // Additive blending
    glEnable(GL_PROGRAM_POINT_SIZE);
    glDisable(GL_DEPTH_TEST);

    if (N > 0) {
        m_particleShader.bind();
        m_particleShader.setMat4("uView",       camera.view());
        m_particleShader.setMat4("uProjection", camera.projection());
        glBindVertexArray(m_vao);
        glDrawArrays(GL_POINTS, 0, N);
        glBindVertexArray(0);
        m_particleShader.unbind();
    }
    glDisable(GL_BLEND);

    // --- 2. Motion blur --- 
    if (fx.enableMotionBlur) {
        m_motionFBO.bind();
        glViewport(0, 0, m_w, m_h);
        m_motionBlurShader.bind();
        m_motionBlurShader.setInt  ("uCurrent",   0);
        m_motionBlurShader.setInt  ("uPrevious",  1);
        m_motionBlurShader.setFloat("uBlurAlpha", fx.motionBlurAlpha);
        m_sceneFBO.bindTex(0);
        m_motionFBO.bindTex(1);     // previous accumulated frame
        glBindVertexArray(m_quadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        // Now motion FBO holds the motion-blurred scene
        // Copy back to scene FBO for bloom
        std::swap(m_sceneFBO, m_motionFBO);
    }

    // --- 3. Bloom ---
    if (fx.enableBloom) {
        bloomPass(fx);
    }

    // --- 4. Composite to default framebuffer ---
    FBO::bindDefault();
    glViewport(0, 0, m_w, m_h);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_BLEND);

    m_screenShader.bind();
    m_screenShader.setInt  ("uScene",        0);
    m_screenShader.setInt  ("uBloom",        1);
    m_screenShader.setFloat("uBloomStrength",fx.enableBloom ? fx.bloomStrength : 0.f);
    m_screenShader.setFloat("uExposure",     fx.exposure);
    m_screenShader.setFloat("uVignetteStr",  fx.vignette);
    m_screenShader.setFloat("uChrAbStr",     fx.chrAberration);
    m_sceneFBO.bindTex(0);
    m_bloomPingFBO.bindTex(1);

    glBindVertexArray(m_quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    m_screenShader.unbind();
}

void Renderer::tickFps() {
    float t = (float)glfwGetTime();
    float dt = t - m_lastTime;
    m_lastTime = t;
    m_fpsAccum += dt;
    ++m_fpsFrames;
    if (m_fpsAccum >= 0.5f) {
        m_fps      = m_fpsFrames / m_fpsAccum;
        m_fpsAccum = 0.f;
        m_fpsFrames = 0;
    }
}
