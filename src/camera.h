#pragma once
#include <glm/glm.hpp>

// 2-D orthographic camera with pan & zoom.
// World coordinates: pixels at zoom=1, centered at the screen.
class Camera {
public:
    Camera(int viewportW, int viewportH);

    // --- Update viewport on resize ---
    void setViewport(int w, int h);

    // --- Input handling ---
    // Call every frame with mouse delta (pixels) while panning
    void pan(float dx, float dy);
    // zoomFactor > 1 => zoom in, < 1 => zoom out
    void zoom(float factor, float screenX, float screenY);

    // --- Getters ---
    glm::mat4 view()       const;
    glm::mat4 projection() const;

    // Convert screen-space pixel coordinate to world coordinate
    glm::vec2 screenToWorld(float sx, float sy) const;

    float zoomLevel() const { return m_zoom; }
    glm::vec2 position() const { return m_pos; }

private:
    int       m_w, m_h;
    glm::vec2 m_pos;      // camera centre in world coords
    float     m_zoom;     // world units per pixel (smaller = more zoomed in)
};
