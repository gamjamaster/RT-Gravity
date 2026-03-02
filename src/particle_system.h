#pragma once
#include "physics.h"
#include <glm/glm.hpp>
#include <vector>
#include <random>
#include <cstdint>

// Spawning presets
enum class SpawnMode {
    SingleMass,      // spawn one heavy attractor + disk of orbiting particles
    GalaxyDisk,      // full spiral galaxy (two arms)
    BinarySystem,    // two attractors orbiting each other
    RandomCloud,     // random cloud
};

class ParticleSystem {
public:
    struct SpawnSettings {
        SpawnMode mode       = SpawnMode::GalaxyDisk;
        float     centerMass = 2000.f;    // central attractor mass
        float     particleMass = 1.f;     // orbiting body mass
        int       count      = 4000;      // number of orbiting particles
        float     radius     = 600.f;     // disk radius
        float     velFactor  = 1.0f;      // multiplier for circular velocity
        float     G          = 200.f;     // must match physics G for circular orbit
    };

    ParticleSystem();

    // --- Spawn presets ---
    void spawnGalaxy  (glm::vec2 origin, const SpawnSettings& s);
    void spawnSingle  (glm::vec2 origin, float mass, glm::vec2 initVel = {0,0});
    void spawnDisk    (glm::vec2 origin, const SpawnSettings& s);
    void spawnBinary  (glm::vec2 origin, const SpawnSettings& s);
    void addOrbiter   (glm::vec2 origin, float mass);  // click → add lightweight orbiter
    void clear        ();

    // --- Integration ---
    void update(const Physics::Settings& phys_s);

    // --- Data access ---
    const std::vector<Particle>& particles() const { return m_particles; }
    std::vector<Particle>&       particles()       { return m_particles; }

    size_t count() const { return m_particles.size(); }

private:
    std::vector<Particle> m_particles;
    Physics               m_physics;
    std::mt19937          m_rng;

    // Compute the tangential circular-orbit velocity at a given radius
    static float circularSpeed(float G, float centralMass, float r);

    Particle makeParticle(glm::vec2 pos, glm::vec2 vel, float mass);
};
