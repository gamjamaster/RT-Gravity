#include "camera.h"
#include <glm/gtc/matrix_transform.hpp>

Camera::Camera(int w, int h)
    : m_w(w), m_h(h), m_pos(0.f, 0.f), m_zoom(1.f)
{}

void Camera::setViewport(int w, int h) {
    m_w = w;
    m_h = h;
}

void Camera::pan(float dx, float dy) {
    // dx/dy are screen pixels; convert to world units
    m_pos.x -= dx * m_zoom;
    m_pos.y += dy * m_zoom;   // y-axis flip (screen down = world up)
}

void Camera::zoom(float factor, float screenX, float screenY) {
    // Zoom toward cursor position
    glm::vec2 worldBefore = screenToWorld(screenX, screenY);
    m_zoom /= factor;
    m_zoom  = glm::clamp(m_zoom, 0.05f, 50.f);
    glm::vec2 worldAfter  = screenToWorld(screenX, screenY);
    m_pos  += worldBefore - worldAfter;
}

glm::mat4 Camera::view() const {
    // Translate so that m_pos is at center
    return glm::translate(glm::mat4(1.f), glm::vec3(-m_pos, 0.f));
}

glm::mat4 Camera::projection() const {
    float hw = (m_w * 0.5f) * m_zoom;
    float hh = (m_h * 0.5f) * m_zoom;
    return glm::ortho(-hw, hw, -hh, hh, -1.f, 1.f);
}

glm::vec2 Camera::screenToWorld(float sx, float sy) const {
    // NDC
    float nx = (sx / m_w) * 2.f - 1.f;
    float ny = 1.f - (sy / m_h) * 2.f;  // flip y
    float hw = (m_w * 0.5f) * m_zoom;
    float hh = (m_h * 0.5f) * m_zoom;
    return m_pos + glm::vec2(nx * hw, ny * hh);
}
