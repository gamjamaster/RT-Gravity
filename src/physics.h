#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <memory>
#include <array>

// ---- Particle (POD layout, cache-friendly) ------------------------------------
struct Particle {
    glm::vec2 pos;
    glm::vec2 vel;
    float     mass;
    float     age;       // seconds alive (used for fade-in)
    float     _pad[2];   // 32-byte align
};

// ---- Barnes-Hut Quad Tree -----------------------------------------------------
struct QuadNode {
    glm::vec2 center;          // of bounding box
    float     halfSize;
    glm::vec2 centerOfMass;
    float     totalMass = 0.f;
    int       particleIdx = -1;   // leaf: index into particles array; -1 = empty/internal
    bool      isLeaf     = true;
    std::array<std::unique_ptr<QuadNode>, 4> children;

    QuadNode(glm::vec2 c, float hs) : center(c), halfSize(hs), centerOfMass(0.f) {}

    bool contains(const glm::vec2& p) const {
        return p.x >= center.x - halfSize && p.x <= center.x + halfSize
            && p.y >= center.y - halfSize && p.y <= center.y + halfSize;
    }

    int quadrant(const glm::vec2& p) const {
        // 0=NE 1=NW 2=SW 3=SE
        bool right = p.x >= center.x;
        bool up    = p.y >= center.y;
        if (right &&  up) return 0;
        if (!right &&  up) return 1;
        if (!right && !up) return 2;
        return 3;
    }
};

// ---- Physics Engine -----------------------------------------------------------
class Physics {
public:
    struct Settings {
        float G         = 200.f;     // gravitational constant
        float dt        = 0.016f;    // base time step (s)
        float theta     = 0.5f;      // Barnes-Hut opening angle
        float softening = 5.f;       // softening length (prevents singularity)
        float damping   = 1.0f;      // velocity damping per step [0.99 - 1.0]
        float timeScale = 1.f;       // global time multiplier
        float maxForce  = 5000.f;    // clamp acceleration
    };

    Physics() = default;

    // Integrate one step: builds tree, computes forces, integrates
    void step(std::vector<Particle>& particles, const Settings& s);

    // Static helper: build / query the tree (exposed for debugging)
    static std::unique_ptr<QuadNode> buildTree(const std::vector<Particle>& p);

private:
    static void insertParticle(QuadNode* node, int idx,
                               const std::vector<Particle>& p, int depth = 0);
    static void updateMass    (QuadNode* node);
    static glm::vec2 calcForce(const QuadNode* node, const Particle& p, float theta, float soft);
    static void subdivide     (QuadNode* node);
};
