#pragma once
// Forward-declare GLFWwindow to avoid pulling in GLFW before glad.h
// (GLFW includes <GL/gl.h> which conflicts with glad's header guards)
struct GLFWwindow;
#include "physics.h"
#include "renderer.h"
#include "particle_system.h"

// All simulation-wide settings driven by ImGui sliders
struct SimSettings {
    // Physics
    Physics::Settings physics;

    // Spawn
    ParticleSystem::SpawnSettings spawn;
    int  spawnModeIndex = 1;  // 0=Single 1=Galaxy 2=Disk 3=Binary

    // Post-FX
    PostFX postfx;

    // Interaction
    float  clickMass      = 2000.f;
    float  clickDragScale = 3.f;
    bool   paused         = false;
    bool   showHelp       = true;

    // Action flags — set by ImGuiLayer, consumed and cleared by main.cpp
    bool   wantsReset       = false;
    bool   wantsResetCamera = false;
    bool   panelVisible     = true;   // show/hide the control panel
};

class ImGuiLayer {
public:
    ImGuiLayer()  = default;
    ~ImGuiLayer() = default;

    void init(GLFWwindow* window);
    void shutdown();

    void beginFrame();
    void endFrame();

    // Returns true if mouse/keyboard consumed by UI
    bool draw(SimSettings& s, int particleCount, float fps);
};
