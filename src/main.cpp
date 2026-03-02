#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <imgui.h>
#include <iostream>
#include <filesystem>

#include "renderer.h"
#include "particle_system.h"
#include "imgui_layer.h"
#include "camera.h"

// ---- Forward declarations ---------------------------------------------------
static void onFramebufferResize(GLFWwindow*, int w, int h);
static void onScroll(GLFWwindow* win, double xoff, double yoff);
static void onKey   (GLFWwindow* win, int key, int, int action, int);
static void GLAPIENTRY glDebugCallback(GLenum src, GLenum type, GLuint id,
    GLenum severity, GLsizei, const GLchar* msg, const void*);

// ---- Globals shared via GLFW user pointer -----------------------------------
struct AppState {
    Renderer*       renderer      = nullptr;
    Camera*         camera        = nullptr;
    ParticleSystem* ps            = nullptr;
    SimSettings*    settings      = nullptr;
    bool            wantsToggleFS = false;
    int             winW = 1600, winH = 900;
};

// ---- Main -------------------------------------------------------------------
int main() {
    // --- GLFW init ---
    if (!glfwInit()) { std::cerr << "GLFW init failed\n"; return 1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 1);
#ifndef NDEBUG
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif

    AppState app;
    GLFWwindow* window = glfwCreateWindow(app.winW, app.winH,
        "RT-Gravity | N-Body Gravity Simulation", nullptr, nullptr);
    if (!window) { std::cerr << "Window creation failed\n"; glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(0);  // uncapped for max physics throughput

    // --- GLAD ---
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "GLAD init failed\n"; return 1;
    }

    // --- Debug callback ---
#ifndef NDEBUG
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(glDebugCallback, nullptr);
    glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION,
        0, nullptr, GL_FALSE);
#endif

    // --- Shader directory (next to executable) ---
    std::string shaderDir = "shaders";

    // --- Create sub-systems ---
    SimSettings settings;
    settings.physics.G          = 200.f;
    settings.spawn.G            = settings.physics.G;
    settings.spawn.mode         = SpawnMode::GalaxyDisk;
    settings.spawn.count        = 4000;
    settings.spawn.centerMass   = 5000.f;

    Camera         camera(app.winW, app.winH);
    Renderer       renderer;
    ParticleSystem ps;
    ImGuiLayer     ui;

    app.renderer  = &renderer;
    app.camera    = &camera;
    app.ps        = &ps;
    app.settings  = &settings;
    glfwSetWindowUserPointer(window, &app);

    // --- Callbacks ---
    glfwSetFramebufferSizeCallback(window, onFramebufferResize);
    glfwSetScrollCallback(window, onScroll);
    glfwSetKeyCallback   (window, onKey);

    // --- Init renderer ---
    if (!renderer.init(app.winW, app.winH, shaderDir)) return 1;

    // --- Init ImGui ---
    ui.init(window);

    // --- Initial scene: galaxy ---
    settings.spawn.mode = SpawnMode::GalaxyDisk;
    ps.spawnGalaxy(glm::vec2(0.f), settings.spawn);

    // ---- Mouse state ----
    bool  leftHeld    = false;
    bool  middleHeld  = false;
    double pressX = 0, pressY = 0;
    double lastMX = 0, lastMY = 0;
    bool   dragged    = false;

    // ---- Main loop ----------------------------------------------------------
    double lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        double now = glfwGetTime();
        double wallDt = now - lastTime;
        lastTime = now;

        // ---- Handle toggle fullscreen ----
        if (app.wantsToggleFS) {
            app.wantsToggleFS = false;
            static bool fs = false;
            static int wx=1600,wy=900,wpx=100,wpy=100;
            if (!fs) {
                glfwGetWindowPos(window, &wpx, &wpy);
                glfwGetWindowSize(window, &wx, &wy);
                GLFWmonitor* mon = glfwGetPrimaryMonitor();
                const GLFWvidmode* vid = glfwGetVideoMode(mon);
                glfwSetWindowMonitor(window, mon, 0, 0,
                    vid->width, vid->height, vid->refreshRate);
                fs = true;
            } else {
                glfwSetWindowMonitor(window, nullptr,
                    wpx, wpy, wx, wy, GLFW_DONT_CARE);
                fs = false;
            }
        }

        // ---- Handle reset (set by UI button or R key) ----
        if (settings.wantsReset) {
            settings.wantsReset = false;
            settings.spawn.mode = static_cast<SpawnMode>(settings.spawnModeIndex);
            settings.spawn.G    = settings.physics.G;
            switch (settings.spawn.mode) {
                case SpawnMode::GalaxyDisk:   ps.spawnGalaxy(glm::vec2(0.f), settings.spawn); break;
                case SpawnMode::SingleMass:   ps.spawnDisk  (glm::vec2(0.f), settings.spawn); break;
                case SpawnMode::BinarySystem: ps.spawnBinary(glm::vec2(0.f), settings.spawn); break;
                default:                      ps.spawnGalaxy(glm::vec2(0.f), settings.spawn); break;
            }
        }

        // ---- Handle camera reset (set by UI "Reset Camera" button) ----
        if (settings.wantsResetCamera) {
            settings.wantsResetCamera = false;
            camera = Camera(app.winW, app.winH);
        }

        // ---- Mouse interaction ----
        double mx, my;
        glfwGetCursorPos(window, &mx, &my);

        // ImGui::GetIO() reflects the PREVIOUS frame's wants — correct for input gating
        bool uiStealing = ImGui::GetIO().WantCaptureMouse;

        // Left button: place attractor
        bool lbDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        bool mbDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;

        if (lbDown && !leftHeld) {
            pressX  = mx; pressY = my;
            lastMX  = mx; lastMY = my;
            leftHeld = true;
            dragged  = false;
        }
        if (leftHeld && lbDown) {
            double dx = mx - lastMX, dy = my - lastMY;
            if (std::abs(dx) + std::abs(dy) > 3.0) dragged = true;
            lastMX = mx; lastMY = my;
        }
        if (leftHeld && !lbDown) {
            leftHeld = false;
            if (!uiStealing) {
                glm::vec2 worldPos = camera.screenToWorld((float)pressX, (float)pressY);
                if (dragged) {
                    // velocity from drag
                    double dx = mx - pressX, dy = my - pressY;
                    glm::vec2 vel((float)dx * settings.clickDragScale,
                                  -(float)dy * settings.clickDragScale);
                    ps.spawnSingle(worldPos, settings.clickMass, vel);
                } else {
                    ps.spawnSingle(worldPos, settings.clickMass, {0,0});
                }
            }
        }

        // Middle button: pan
        if (mbDown && !middleHeld) {
            lastMX = mx; lastMY = my;
            middleHeld = true;
        }
        if (middleHeld && mbDown) {
            camera.pan((float)(mx - lastMX), (float)(my - lastMY));
            lastMX = mx; lastMY = my;
        }
        if (!mbDown) middleHeld = false;

        // ---- Physics step ----
        if (!settings.paused) {
            // Subdivide wall time into fixed physics steps for stability
            const double physDt   = 0.016;  // ~60 Hz physics
            static double accumDt = 0.0;
            accumDt += wallDt;
            int steps = 0;
            while (accumDt >= physDt && steps < 4) {
                settings.physics.dt = (float)physDt;
                ps.update(settings.physics);
                accumDt -= physDt;
                ++steps;
            }
        }

        // ---- UI (build draw list only — no GL calls yet) ----
        ui.beginFrame();
        ui.draw(settings, (int)ps.count(), renderer.fps());
        // NOTE: endFrame is called AFTER renderer.render so UI draws on top

        // ---- Render particles + post-processing ----
        renderer.render(ps.particles(), camera, settings.postfx);

        // ---- Flush ImGui on top of the final frame ----
        ui.endFrame();

        glfwSwapBuffers(window);
    }

    // ---- Cleanup ----
    ui.shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}

// ---- Callbacks --------------------------------------------------------------

static void onFramebufferResize(GLFWwindow* win, int w, int h) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(win));
    if (!app || w == 0 || h == 0) return;
    app->winW = w; app->winH = h;
    glViewport(0, 0, w, h);
    app->renderer->resize(w, h);
    app->camera->setViewport(w, h);
}

static void onScroll(GLFWwindow* win, double /*xoff*/, double yoff) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(win));
    if (!app) return;
    // Don't zoom if ImGui is consuming the event
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) return;
    double mx, my;
    glfwGetCursorPos(win, &mx, &my);
    float factor = (yoff > 0) ? 1.12f : 1.f / 1.12f;
    app->camera->zoom(factor, (float)mx, (float)my);
}

static void onKey(GLFWwindow* win, int key, int, int action, int) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(win));
    if (!app) return;
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureKeyboard) return;

    if (action == GLFW_PRESS) {
        switch (key) {
            case GLFW_KEY_SPACE:  app->settings->paused       ^= true; break;
            case GLFW_KEY_H:      app->settings->panelVisible ^= true; break;
            case GLFW_KEY_R:      app->settings->wantsReset    = true; break;
            case GLFW_KEY_F:      app->wantsToggleFS           = true; break;
            case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(win, GLFW_TRUE); break;
            case GLFW_KEY_C:      app->ps->clear(); break;
            default: break;
        }
    }
}

static void GLAPIENTRY glDebugCallback(GLenum, GLenum type, GLuint,
    GLenum severity, GLsizei, const GLchar* msg, const void*) {
    if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) return;
    std::cerr << "[GL " << (type == GL_DEBUG_TYPE_ERROR ? "ERROR" : "DEBUG") << "]: " << msg << "\n";
}
