#include "physics.h"
#include <cmath>
#include <algorithm>
#include <cassert>

// OpenMP accelerates the per-particle force accumulation loop
#ifdef _OPENMP
#include <omp.h>
#endif

// ---- Tree construction --------------------------------------------------------

static constexpr int MAX_DEPTH = 32;
static constexpr float WORLD_HALF = 500000.f;  // large enough for any simulation

std::unique_ptr<QuadNode> Physics::buildTree(const std::vector<Particle>& p) {
    if (p.empty()) return nullptr;

    // Determine bounding box
    float minX =  1e30f, minY =  1e30f;
    float maxX = -1e30f, maxY = -1e30f;
    for (auto& q : p) {
        minX = std::min(minX, q.pos.x);
        minY = std::min(minY, q.pos.y);
        maxX = std::max(maxX, q.pos.x);
        maxY = std::max(maxY, q.pos.y);
    }
    float cx = (minX + maxX) * 0.5f;
    float cy = (minY + maxY) * 0.5f;
    float hs = std::max(maxX - minX, maxY - minY) * 0.5f + 1.f;

    auto root = std::make_unique<QuadNode>(glm::vec2(cx, cy), hs);

    for (int i = 0; i < (int)p.size(); ++i)
        insertParticle(root.get(), i, p);

    updateMass(root.get());
    return root;
}

void Physics::subdivide(QuadNode* node) {
    float hs = node->halfSize * 0.5f;
    // NE NW SW SE
    glm::vec2 c = node->center;
    node->children[0] = std::make_unique<QuadNode>(c + glm::vec2( hs,  hs), hs);
    node->children[1] = std::make_unique<QuadNode>(c + glm::vec2(-hs,  hs), hs);
    node->children[2] = std::make_unique<QuadNode>(c + glm::vec2(-hs, -hs), hs);
    node->children[3] = std::make_unique<QuadNode>(c + glm::vec2( hs, -hs), hs);
    node->isLeaf = false;
}

void Physics::insertParticle(QuadNode* node, int idx,
                              const std::vector<Particle>& p, int depth) {
    if (depth > MAX_DEPTH) return;   // prevent infinite recursion at same pos

    if (node->isLeaf && node->totalMass == 0.f) {
        // Empty leaf: place particle here
        node->particleIdx  = idx;
        node->centerOfMass = p[idx].pos;
        node->totalMass    = p[idx].mass;
        return;
    }

    if (node->isLeaf) {
        // Occupied leaf: subdivide and re-insert existing particle
        subdivide(node);
        int   existingIdx = node->particleIdx;
        node->particleIdx = -1;
        int q0 = node->quadrant(p[existingIdx].pos);
        insertParticle(node->children[q0].get(), existingIdx, p, depth + 1);
    }

    // Internal node: insert new particle into correct child
    int q = node->quadrant(p[idx].pos);
    insertParticle(node->children[q].get(), idx, p, depth + 1);
}

void Physics::updateMass(QuadNode* node) {
    if (!node) return;
    if (node->isLeaf) return;   // already set during insert

    node->totalMass    = 0.f;
    node->centerOfMass = glm::vec2(0.f);

    for (auto& child : node->children) {
        if (!child || child->totalMass == 0.f) continue;
        updateMass(child.get());
        node->totalMass    += child->totalMass;
        node->centerOfMass += child->centerOfMass * child->totalMass;
    }
    if (node->totalMass > 0.f)
        node->centerOfMass /= node->totalMass;
}

// ---- Force calculation (Barnes-Hut traversal) ---------------------------------

glm::vec2 Physics::calcForce(const QuadNode* node, const Particle& p,
                              float theta, float soft) {
    if (!node || node->totalMass == 0.f) return glm::vec2(0.f);

    glm::vec2 diff = node->centerOfMass - p.pos;
    float     dist2 = glm::dot(diff, diff) + soft * soft;
    float     dist  = std::sqrt(dist2);

    // Barnes-Hut criterion: s/d < theta  or  leaf node
    if (node->isLeaf || (node->halfSize * 2.f / dist) < theta) {
        // Treat as single body
        // Avoid self-interaction for the leaf that IS this particle
        if (node->isLeaf && node->particleIdx >= 0) {
            glm::vec2 selfPos = p.pos;  // same position check
            if (glm::length(node->centerOfMass - selfPos) < 0.001f && 
                std::abs(node->totalMass - p.mass) < 0.001f)
                return glm::vec2(0.f);
        }
        // F / m1 = G * m2 / r^2 * direction
        float accel = node->totalMass / dist2;   // G factored in caller
        return diff / dist * accel;
    }

    // Recurse into children
    glm::vec2 force(0.f);
    for (auto& child : node->children) {
        if (child && child->totalMass > 0.f)
            force += calcForce(child.get(), p, theta, soft);
    }
    return force;
}

// ---- Integration step ---------------------------------------------------------

void Physics::step(std::vector<Particle>& particles, const Settings& s) {
    if (particles.empty()) return;

    float dt   = s.dt * s.timeScale;
    float G    = s.G;
    int   N    = (int)particles.size();

    // Build Barnes-Hut tree
    auto root = buildTree(particles);

    // Compute accelerations (parallel)
    std::vector<glm::vec2> acc(N, glm::vec2(0.f));

#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic, 64)
#endif
    for (int i = 0; i < N; ++i) {
        glm::vec2 a = Physics::calcForce(root.get(), particles[i], s.theta, s.softening);
        // Clamp to prevent explosion
        float len = glm::length(a);
        if (len > s.maxForce) a *= s.maxForce / len;
        acc[i] = a * G;
    }

    // Leapfrog integration
    for (int i = 0; i < N; ++i) {
        particles[i].vel += acc[i] * dt;
        particles[i].vel *= s.damping;
        particles[i].pos += particles[i].vel * dt;
        particles[i].age += dt;
    }
}
