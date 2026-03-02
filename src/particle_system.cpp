#include "particle_system.h"
#include <cmath>
#include <algorithm>
#include <glm/geometric.hpp>

static constexpr float PI = 3.14159265358979f;

ParticleSystem::ParticleSystem() : m_rng(42) {}

// ---- Helpers ------------------------------------------------------------------

float ParticleSystem::circularSpeed(float G, float centralMass, float r) {
    if (r < 1e-3f) return 0.f;
    return std::sqrt(G * centralMass / r);
}

Particle ParticleSystem::makeParticle(glm::vec2 pos, glm::vec2 vel, float mass) {
    Particle p{};
    p.pos  = pos;
    p.vel  = vel;
    p.mass = mass;
    p.age  = 0.f;
    return p;
}

// ---- Clear --------------------------------------------------------------------

void ParticleSystem::clear() { m_particles.clear(); }

// ---- Galaxy disk (two spiral arms) -------------------------------------------

void ParticleSystem::spawnGalaxy(glm::vec2 origin, const SpawnSettings& s) {
    m_particles.clear();

    // Central supermassive attractor
    m_particles.push_back(makeParticle(origin, {0,0}, s.centerMass));

    std::uniform_real_distribution<float> rDist(20.f, s.radius);
    std::uniform_real_distribution<float> scatterAngle(-0.3f, 0.3f);
    std::uniform_real_distribution<float> scatterR(-15.f, 15.f);
    std::normal_distribution<float>       velScatter(0.f, 8.f);

    for (int i = 0; i < s.count; ++i) {
        // Two-arm parametric galaxy
        float r     = rDist(m_rng);
        float arm   = (i % 2 == 0) ? 0.f : PI;
        float angle = arm + r / s.radius * 3.5f * PI + scatterAngle(m_rng);

        glm::vec2 pos(origin.x + r * std::cos(angle) + scatterR(m_rng),
                      origin.y + r * std::sin(angle) + scatterR(m_rng));

        // Tangential velocity for circular orbit
        float v = circularSpeed(s.G, s.centerMass, r) * s.velFactor;
        glm::vec2 vel(
            -v * std::sin(angle) + velScatter(m_rng),
             v * std::cos(angle) + velScatter(m_rng)
        );

        m_particles.push_back(makeParticle(pos, vel, s.particleMass));
    }
}

// ---- Random cloud -------------------------------------------------------------

void ParticleSystem::spawnDisk(glm::vec2 origin, const SpawnSettings& s) {
    m_particles.clear();
    m_particles.push_back(makeParticle(origin, {0,0}, s.centerMass));

    std::uniform_real_distribution<float> rDist(10.f, s.radius);
    std::uniform_real_distribution<float> aDist(0.f, 2.f * PI);
    std::normal_distribution<float>       vScatter(0.f, 10.f);

    for (int i = 0; i < s.count; ++i) {
        float r     = rDist(m_rng);
        float angle = aDist(m_rng);
        glm::vec2 pos(origin.x + r * std::cos(angle),
                      origin.y + r * std::sin(angle));
        float v = circularSpeed(s.G, s.centerMass, r) * s.velFactor;
        glm::vec2 vel(-v * std::sin(angle) + vScatter(m_rng),
                       v * std::cos(angle) + vScatter(m_rng));
        m_particles.push_back(makeParticle(pos, vel, s.particleMass));
    }
}

// ---- Binary attractor system -------------------------------------------------

void ParticleSystem::spawnBinary(glm::vec2 origin, const SpawnSettings& s) {
    m_particles.clear();

    float sep    = s.radius * 0.3f;
    float m1     = s.centerMass;
    float m2     = s.centerMass * 0.6f;
    float mTotal = m1 + m2;

    // Circular orbit velocities (equal & opposite momentum)
    float v1 = circularSpeed(s.G, m2, sep * m2 / mTotal) * 0.9f;
    float v2 = circularSpeed(s.G, m1, sep * m1 / mTotal) * 0.9f;

    m_particles.push_back(makeParticle(
        origin + glm::vec2(-sep * m2 / mTotal, 0), {0,  v1}, m1));
    m_particles.push_back(makeParticle(
        origin + glm::vec2( sep * m1 / mTotal, 0), {0, -v2}, m2));

    // Disk around COM
    std::uniform_real_distribution<float> rDist(20.f, s.radius);
    std::uniform_real_distribution<float> aDist(0.f, 2.f * PI);
    std::normal_distribution<float>       vScatter(0.f, 8.f);

    for (int i = 0; i < s.count; ++i) {
        float r     = rDist(m_rng);
        float angle = aDist(m_rng);
        glm::vec2 pos(origin.x + r * std::cos(angle),
                      origin.y + r * std::sin(angle));
        float v = circularSpeed(s.G, mTotal, r) * s.velFactor;
        glm::vec2 vel(-v * std::sin(angle) + vScatter(m_rng),
                       v * std::cos(angle) + vScatter(m_rng));
        m_particles.push_back(makeParticle(pos, vel, s.particleMass));
    }
}

// ---- Single mass (click) ------------------------------------------------------

void ParticleSystem::spawnSingle(glm::vec2 origin, float mass, glm::vec2 initVel) {
    m_particles.push_back(makeParticle(origin, initVel, mass));
}

void ParticleSystem::addOrbiter(glm::vec2 origin, float mass) {
    // Find nearest heavy body and orbit around it
    float bestDist = 1e30f;
    glm::vec2 comVel(0.f);
    glm::vec2 comPos(0.f);
    float comMass = 0.f;

    for (auto& p : m_particles) {
        if (p.mass > 10.f) {
            float d = glm::length(origin - p.pos);
            if (d < bestDist) {
                bestDist = d;
                comPos   = p.pos;
                comMass  = p.mass;
                comVel   = p.vel;
            }
        }
    }

    glm::vec2 vel = comVel;
    if (comMass > 0.f && bestDist > 5.f) {
        glm::vec2 dir = origin - comPos;
        glm::vec2 tang(-dir.y, dir.x);
        float len = glm::length(tang);
        if (len > 0.f) {
            float speed = circularSpeed(100.f /*G guess*/, comMass, bestDist) * 1.0f;
            vel += glm::normalize(tang) * speed;
        }
    }
    m_particles.push_back(makeParticle(origin, vel, mass));
}

// ---- Update ------------------------------------------------------------------

void ParticleSystem::update(const Physics::Settings& s) {
    m_physics.step(m_particles, s);
}
