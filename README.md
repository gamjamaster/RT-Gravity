# RT-Gravity — Real-Time N-Body Gravity Simulation

> Click anywhere. Watch a galaxy form.

A real-time interactive gravity simulation with spiral galaxy generation,
Barnes–Hut O(n log n) physics, and HDR post-processing (Bloom, Motion Blur,
Chromatic Aberration, Vignette).

---

## Screenshots / Features

| Feature | Detail |
|---|---|
| **Physics** | Barnes–Hut quad-tree, O(n log n), OpenMP parallel |
| **Particles** | Up to ~10 000 at 60 fps (GPU instanced point sprites) |
| **Visuals** | HDR Bloom · Motion Blur · Chromatic Aberration · Vignette · Tone mapping |
| **Color** | Velocity → blue shift · Mass → warm/orange · Black holes → purple |
| **Spawn** | Galaxy arms · Uniform disk · Binary system · Click-to-place |
| **UI** | ImGui panel: G, time-scale, particle count, post-fx sliders |

---

## Requirements

| Tool | Version |
|---|---|
| CMake | ≥ 3.20 |
| C++ compiler | MSVC 2022+ **or** GCC 12+ **or** Clang 15+ |
| Git | any recent (for FetchContent) |
| GPU | OpenGL 4.6 Core |

> **Windows:** Visual Studio 2022 with "Desktop development with C++" workload.

---

## Build (Windows — Visual Studio)

```bat
git clone <this-repo> RT-Gravity
cd RT-Gravity
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
cd build\Release
RT-Gravity.exe
```

## Build (Windows — MinGW / MSYS2)

```bash
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
cd build
./RT-Gravity.exe
```

## Build (Linux / macOS)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/RT-Gravity
```

---

## Controls

| Input | Action |
|---|---|
| **Left-click** | Place a heavy attractor |
| **Left-click drag** | Place attractor + give velocity |
| **Scroll wheel** | Zoom (toward cursor) |
| **Middle-drag** | Pan camera |
| **Space** | Pause / Resume |
| **R** | Reset scene (respawn current preset) |
| **C** | Clear all particles |
| **F** | Toggle fullscreen |
| **Esc** | Quit |

---

## Architecture

```
RT-Gravity/
├── CMakeLists.txt            # FetchContent: GLFW, GLAD, GLM, ImGui
├── shaders/
│   ├── particle.vert/.frag   # Point-sprite particles, HSV color by speed/mass
│   ├── screen.vert           # Fullscreen quad
│   ├── bloom_bright.frag     # Bright-pass extraction
│   ├── bloom_blur.frag       # Separable Gaussian blur (ping-pong)
│   ├── composite.frag        # Tone-map + bloom add + vignette + chr.aberr.
│   └── motion_blur.frag      # Temporal accumulation blur
└── src/
    ├── main.cpp              # GLFW window, input loop, OpenGL debug
    ├── shader.h/.cpp         # GLSL load/compile/link + uniform cache
    ├── camera.h/.cpp         # 2D ortho camera (pan, zoom toward cursor)
    ├── physics.h/.cpp        # Barnes–Hut quad tree + Leapfrog integrator
    ├── particle_system.h/.cpp# Galaxy / disk / binary spawners
    ├── renderer.h/.cpp       # OpenGL pipeline: instanced draw + post-fx FBOs
    └── imgui_layer.h/.cpp    # Dear ImGui panel + dark space theme
```

### Physics Details

$$F = \frac{G \cdot m_1 \cdot m_2}{r^2 + \epsilon^2}$$

Where $\epsilon$ is the softening length (prevents singularity at $r=0$).

**Barnes–Hut criterion:** a cell of size $s$ at distance $d$ is treated as a
single body when $s/d < \theta$ (default $\theta = 0.5$).

Integration uses the **Leapfrog / Velocity Verlet** scheme for energy
conservation over long runs.

---

## Tuning Tips

- Lower **Theta** → more accurate, slower (0.3 = very accurate, 0.8 = fast).
- **Softening** 5–15 → smooth realistic orbits; <1 → sharp singularities.
- **Damping** < 1.0 → spiral arms tighten faster (0.999 looks good).
- **Time Scale** > 5 → galaxy collapse in seconds.
- Spawn two galaxies → watch them merge!

---

## Extending

- `SpawnMode::GalaxyCollision` — spawn two offset galaxies with approaching velocities.
- GPU Compute Shader backend — replace the CPU Barnes–Hut with a GLSL compute pass for >50 000 particles.
- Audio reactivity — FFT audio → modulate `clickMass` on beat.
