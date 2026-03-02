#include "imgui_layer.h"
// glad MUST come before any GLFW or GL includes
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <cstdio>

// ---- Helpers -----------------------------------------------------------------

static void Tooltip(const char* text) {
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
        ImGui::SetTooltip("%s", text);
    }
}

// Wider full-width slider wrapper
static bool SliderF(const char* label, const char* tip,
                    float* v, float vmin, float vmax,
                    const char* fmt = "%.2f",
                    ImGuiSliderFlags flags = 0) {
    bool r = ImGui::SliderFloat(label, v, vmin, vmax, fmt, flags);
    Tooltip(tip);
    return r;
}
static bool SliderI(const char* label, const char* tip, int* v, int vmin, int vmax) {
    bool r = ImGui::SliderInt(label, v, vmin, vmax);
    Tooltip(tip);
    return r;
}

// Draws one of the 4 preset cards. Returns true if clicked.
static bool PresetCard(const char* icon, const char* name,
                       const char* desc, bool selected, float w) {
    ImVec2 sz(w, 52.f);
    ImVec4 bg   = selected
        ? ImVec4(0.35f, 0.15f, 0.65f, 1.f)
        : ImVec4(0.12f, 0.06f, 0.22f, 1.f);
    ImVec4 hov  = ImVec4(0.28f, 0.12f, 0.52f, 1.f);
    ImVec4 act  = ImVec4(0.45f, 0.20f, 0.80f, 1.f);

    ImGui::PushStyleColor(ImGuiCol_Button,        bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,  hov);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,   act);
    ImGui::PushStyleVar  (ImGuiStyleVar_FrameRounding, 6.f);

    // Build label: icon + name + small desc  (## suffix = unique id)
    char lbl[128];
    std::snprintf(lbl, sizeof(lbl), "%s %s\n%s##card_%s", icon, name, desc, name);
    bool clicked = ImGui::Button(lbl, sz);

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    return clicked;
}

// ---- Init / Shutdown ---------------------------------------------------------

void ImGuiLayer::init(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename  = nullptr;   // don't write imgui.ini

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding     = 10.f;
    style.FrameRounding      = 6.f;
    style.GrabRounding       = 6.f;
    style.ScrollbarRounding  = 6.f;
    style.PopupRounding      = 6.f;
    style.ItemSpacing        = ImVec2(8.f, 6.f);
    style.FramePadding       = ImVec2(8.f, 4.f);
    style.WindowPadding      = ImVec2(12.f, 10.f);
    style.Alpha              = 0.97f;
    style.WindowBorderSize   = 0.f;
    style.FrameBorderSize    = 0.f;
    style.SeparatorTextBorderSize = 2.f;

    auto& c = style.Colors;
    // Backgrounds
    c[ImGuiCol_WindowBg]          = ImVec4(0.05f, 0.05f, 0.11f, 0.95f);
    c[ImGuiCol_PopupBg]           = ImVec4(0.07f, 0.07f, 0.14f, 0.98f);
    c[ImGuiCol_ChildBg]           = ImVec4(0.08f, 0.04f, 0.16f, 0.50f);
    // Frames
    c[ImGuiCol_FrameBg]           = ImVec4(0.10f, 0.05f, 0.20f, 1.f);
    c[ImGuiCol_FrameBgHovered]    = ImVec4(0.16f, 0.08f, 0.30f, 1.f);
    c[ImGuiCol_FrameBgActive]     = ImVec4(0.22f, 0.10f, 0.42f, 1.f);
    // Titles
    c[ImGuiCol_TitleBg]           = ImVec4(0.06f, 0.03f, 0.14f, 1.f);
    c[ImGuiCol_TitleBgActive]     = ImVec4(0.12f, 0.06f, 0.26f, 1.f);
    // Headers (CollapsingHeader)
    c[ImGuiCol_Header]            = ImVec4(0.18f, 0.08f, 0.36f, 1.f);
    c[ImGuiCol_HeaderHovered]     = ImVec4(0.28f, 0.13f, 0.55f, 1.f);
    c[ImGuiCol_HeaderActive]      = ImVec4(0.40f, 0.20f, 0.72f, 1.f);
    // Buttons
    c[ImGuiCol_Button]            = ImVec4(0.18f, 0.08f, 0.35f, 1.f);
    c[ImGuiCol_ButtonHovered]     = ImVec4(0.32f, 0.14f, 0.60f, 1.f);
    c[ImGuiCol_ButtonActive]      = ImVec4(0.50f, 0.22f, 0.88f, 1.f);
    // Sliders
    c[ImGuiCol_SliderGrab]        = ImVec4(0.52f, 0.30f, 0.95f, 1.f);
    c[ImGuiCol_SliderGrabActive]  = ImVec4(0.72f, 0.50f, 1.00f, 1.f);
    // Checkmarks, tabs
    c[ImGuiCol_CheckMark]         = ImVec4(0.72f, 0.50f, 1.00f, 1.f);
    c[ImGuiCol_Tab]               = ImVec4(0.10f, 0.05f, 0.20f, 1.f);
    c[ImGuiCol_TabHovered]        = ImVec4(0.32f, 0.14f, 0.60f, 1.f);
    c[ImGuiCol_TabActive]         = ImVec4(0.22f, 0.10f, 0.42f, 1.f);
    // Text
    c[ImGuiCol_Text]              = ImVec4(0.90f, 0.90f, 1.00f, 1.f);
    c[ImGuiCol_TextDisabled]      = ImVec4(0.45f, 0.40f, 0.60f, 1.f);
    // Separator
    c[ImGuiCol_Separator]         = ImVec4(0.25f, 0.12f, 0.45f, 1.f);
    c[ImGuiCol_SeparatorHovered]  = ImVec4(0.45f, 0.22f, 0.80f, 1.f);

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 460");
}

void ImGuiLayer::shutdown() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void ImGuiLayer::beginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void ImGuiLayer::endFrame() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

// ---- Main draw ---------------------------------------------------------------

bool ImGuiLayer::draw(SimSettings& s, int particleCount, float fps) {
    ImGuiIO& io = ImGui::GetIO();
    const float PAD = 10.f;

    // =========================================================
    // TOP BAR  (fixed, full-width, always visible)
    // =========================================================
    const float topH = 38.f;
    ImGui::SetNextWindowPos (ImVec2(0, 0), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, topH), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.82f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.f, 5.f));
    ImGui::Begin("##topbar", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleVar();

    // Title
    ImGui::TextColored(ImVec4(0.75f, 0.55f, 1.f, 1.f), "RT-GRAVITY");
    ImGui::SameLine(0, 16);
    ImGui::TextDisabled("|");
    ImGui::SameLine(0, 16);

    // Stats
    char statBuf[128];
    std::snprintf(statBuf, sizeof(statBuf),
        "FPS: %.0f   Particles: %d   Time x%.1f%s",
        fps, particleCount, s.physics.timeScale,
        s.paused ? "  [PAUSED]" : "");
    if (s.paused)
        ImGui::TextColored(ImVec4(1.f, 0.7f, 0.2f, 1.f), "%s", statBuf);
    else
        ImGui::TextColored(ImVec4(0.7f, 0.85f, 1.f, 1.f), "%s", statBuf);

    // Right-side: toggle panel button
    const char* toggleLabel = s.panelVisible ? "<< Hide" : ">> Show";
    ImGui::SameLine(io.DisplaySize.x - 80.f);
    if (ImGui::SmallButton(toggleLabel))
        s.panelVisible = !s.panelVisible;

    ImGui::End();

    if (!s.panelVisible) {
        // Still draw a tiny hotkey reminder bottom-left
        ImGui::SetNextWindowPos(ImVec2(PAD, io.DisplaySize.y - 28.f), ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.45f);
        ImGui::Begin("##hint", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::TextDisabled("H: show panel   Space: pause   R: reset   F: fullscreen");
        ImGui::End();
        return io.WantCaptureMouse || io.WantCaptureKeyboard;
    }

    // =========================================================
    // SIDE PANEL
    // =========================================================
    const float panelW = 340.f;
    ImGui::SetNextWindowPos (ImVec2(PAD, topH + PAD), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(panelW, io.DisplaySize.y - topH - PAD * 2.f),
                             ImGuiCond_Always);
    ImGui::Begin("##panel", nullptr,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize   | ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoSavedSettings);

    const float btnW  = ImGui::GetContentRegionAvail().x;
    const float halfW = (btnW - ImGui::GetStyle().ItemSpacing.x) * 0.5f;

    // ---------------------------------------------------------
    // SECTION: Presets
    // ---------------------------------------------------------
    ImGui::SeparatorText("  Scene Preset  ");
    ImGui::Spacing();

    static const struct { const char* icon; const char* name; const char* desc; } kPresets[4] = {
        { "*",  "Single",   "one heavy body" },
        { "@",  "Galaxy",   "spiral arms"    },
        { "O",  "Disk",     "uniform ring"   },
        { "8",  "Binary",   "two attractors" },
    };

    const float cardW = (btnW - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    for (int i = 0; i < 4; ++i) {
        if (i % 2 == 1) ImGui::SameLine();
        bool sel = (s.spawnModeIndex == i);
        if (PresetCard(kPresets[i].icon, kPresets[i].name,
                       kPresets[i].desc, sel, cardW))
            s.spawnModeIndex = i;
    }

    ImGui::Spacing();

    // Spawn button — full width, prominent
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.28f, 0.10f, 0.55f, 1.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,  ImVec4(0.42f, 0.18f, 0.80f, 1.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,   ImVec4(0.60f, 0.28f, 1.00f, 1.f));
    if (ImGui::Button("  Spawn / Reset Scene  ", ImVec2(btnW, 32.f))) {
        s.spawn.mode = static_cast<SpawnMode>(s.spawnModeIndex);
        s.wantsReset = true;
    }
    ImGui::PopStyleColor(3);
    Tooltip("Respawn all particles using the selected preset");

    ImGui::Spacing();

    // ---------------------------------------------------------
    // SECTION: Spawn Parameters
    // ---------------------------------------------------------
    if (ImGui::CollapsingHeader("Spawn Parameters")) {
        ImGui::PushItemWidth(btnW * 0.55f);
        SliderF("Center Mass",    "Mass of the central attractor",
                &s.spawn.centerMass,   100.f, 50000.f, "%.0f", ImGuiSliderFlags_Logarithmic);
        SliderF("Particle Mass",  "Mass of each orbiting particle",
                &s.spawn.particleMass,   0.1f,   50.f,  "%.1f");
        SliderI("Particle Count", "Total number of orbiting bodies",
                &s.spawn.count, 100, 12000);
        SliderF("Disk Radius",    "Radius of the initial disk/cloud",
                &s.spawn.radius, 100.f, 2000.f, "%.0f");
        SliderF("Orbital Speed",  "Multiplier on circular orbit velocity (1.0 = stable)",
                &s.spawn.velFactor, 0.1f, 2.f, "%.2f");
        ImGui::PopItemWidth();
        ImGui::Spacing();
    }

    // ---------------------------------------------------------
    // SECTION: Physics
    // ---------------------------------------------------------
    if (ImGui::CollapsingHeader("Physics", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushItemWidth(btnW * 0.55f);
        SliderF("Gravity (G)",   "Gravitational constant. Higher = stronger pull",
                &s.physics.G, 10.f, 2000.f, "%.0f");
        SliderF("Time Scale",    "Simulation speed multiplier. >1 fast-forwards",
                &s.physics.timeScale,  0.0f, 10.f, "%.2f");
        SliderF("Softening",     "Prevents infinite force at r=0. Higher = smoother but less sharp",
                &s.physics.softening, 0.5f, 50.f, "%.1f");
        SliderF("Damping",       "Velocity decay per step. <1 causes spirals to tighten",
                &s.physics.damping, 0.990f, 1.0f, "%.4f");
        SliderF("Theta (B-H)",   "Barnes-Hut threshold. Lower = more accurate but slower (0.3-0.8)",
                &s.physics.theta, 0.1f, 1.5f, "%.2f");
        ImGui::PopItemWidth();
        ImGui::Spacing();

        // Pause / Resume — full width
        const char* pauseLabel = s.paused ? "  Resume Simulation  " : "  Pause Simulation  ";
        ImVec4 pauseCol = s.paused
            ? ImVec4(0.15f, 0.40f, 0.15f, 1.f)
            : ImVec4(0.35f, 0.18f, 0.10f, 1.f);
        ImGui::PushStyleColor(ImGuiCol_Button, pauseCol);
        if (ImGui::Button(pauseLabel, ImVec2(btnW, 28.f)))
            s.paused = !s.paused;
        ImGui::PopStyleColor();
        Tooltip("Space key also toggles pause");
    }

    ImGui::Spacing();

    // ---------------------------------------------------------
    // SECTION: Click Interaction
    // ---------------------------------------------------------
    if (ImGui::CollapsingHeader("Click Interaction")) {
        ImGui::PushItemWidth(btnW * 0.55f);
        SliderF("Click Mass",  "Mass of attractor placed when you left-click",
                &s.clickMass, 10.f, 100000.f, "%.0f", ImGuiSliderFlags_Logarithmic);
        SliderF("Drag Speed",  "Drag to give initial velocity. Higher = faster fling",
                &s.clickDragScale, 0.5f, 20.f, "%.1f");
        ImGui::PopItemWidth();

        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.85f, 1.f, 1.f));
        ImGui::TextWrapped("Left-click to place a mass.\nDrag to fling it at speed.");
        ImGui::PopStyleColor();
        ImGui::Spacing();
    }

    // ---------------------------------------------------------
    // SECTION: Visual Effects
    // ---------------------------------------------------------
    if (ImGui::CollapsingHeader("Visual Effects")) {
        ImGui::PushItemWidth(btnW * 0.55f);

        // Bloom row
        ImGui::Checkbox("Bloom", &s.postfx.enableBloom);
        Tooltip("Adds a glow around bright particles");
        if (s.postfx.enableBloom) {
            ImGui::Indent(16.f);
            SliderF("Threshold", "Brightness level needed to contribute to bloom",
                    &s.postfx.bloomThreshold, 0.1f, 2.f, "%.2f");
            SliderF("Strength",  "How bright the bloom glow appears",
                    &s.postfx.bloomStrength, 0.f, 4.f, "%.2f");
            SliderI("Blur Passes","More passes = wider, softer glow (costs GPU)",
                    &s.postfx.bloomPasses, 1, 10);
            ImGui::Unindent(16.f);
        }

        ImGui::Spacing();

        // Motion blur row
        ImGui::Checkbox("Motion Blur", &s.postfx.enableMotionBlur);
        Tooltip("Temporal trail — makes fast particles leave streaks");
        if (s.postfx.enableMotionBlur) {
            ImGui::Indent(16.f);
            SliderF("Trail Length", "Higher = longer trails (0.95 = very long)",
                    &s.postfx.motionBlurAlpha, 0.5f, 0.98f, "%.3f");
            ImGui::Unindent(16.f);
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        SliderF("Exposure",        "Overall brightness of the final image",
                &s.postfx.exposure, 0.3f, 4.f, "%.2f");
        SliderF("Vignette",        "Dark edge falloff around the screen",
                &s.postfx.vignette, 0.f, 1.f, "%.2f");
        SliderF("Chr. Aberration", "Colour fringing at screen edges",
                &s.postfx.chrAberration, 0.f, 2.f, "%.2f");

        ImGui::PopItemWidth();
        ImGui::Spacing();
    }

    // ---------------------------------------------------------
    // SECTION: Camera
    // ---------------------------------------------------------
    if (ImGui::CollapsingHeader("Camera")) {
        if (ImGui::Button("Reset Camera", ImVec2(btnW, 26.f)))
            s.wantsResetCamera = true;
        Tooltip("Return to the default zoom and position");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.85f, 1.f, 1.f));
        ImGui::TextWrapped("Scroll: zoom   Middle-drag: pan");
        ImGui::PopStyleColor();
    }

    // ---------------------------------------------------------
    // SECTION: Help
    // ---------------------------------------------------------
    if (ImGui::CollapsingHeader("Keyboard Shortcuts")) {
        ImGui::Spacing();
        auto Row = [](const char* key, const char* action) {
            ImGui::TextColored(ImVec4(0.75f, 0.55f, 1.f, 1.f), "%-12s", key);
            ImGui::SameLine();
            ImGui::TextUnformatted(action);
        };
        Row("Space",       "Pause / Resume");
        Row("R",           "Reset scene");
        Row("C",           "Clear all particles");
        Row("F",           "Toggle fullscreen");
        Row("H",           "Show / hide this panel");
        Row("Esc",         "Quit");
        Row("Left-click",  "Place attractor");
        Row("Click+drag",  "Place with velocity");
        Row("Scroll",      "Zoom camera");
        Row("Mid-drag",    "Pan camera");
        ImGui::Spacing();
    }

    ImGui::End(); // panel

    return io.WantCaptureMouse || io.WantCaptureKeyboard;
}
