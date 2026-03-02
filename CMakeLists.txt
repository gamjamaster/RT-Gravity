cmake_minimum_required(VERSION 3.20)
project(RT-Gravity VERSION 1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- CMake 4.x compatibility -------------------------------------------------
# CMake 4.0 removed backward compat for cmake_minimum_required < 3.5.
# Setting CMAKE_POLICY_VERSION_MINIMUM=3.5 in the cache lets all FetchContent
# sub-projects (GLAD 0.1.36, GLM 0.9.9.8, GLFW 3.x) configure without errors.
if(NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
    set(CMAKE_POLICY_VERSION_MINIMUM "3.5" CACHE STRING
        "Minimum CMake policy version for subprojects (CMake 4.x compat)" FORCE)
endif()
# CMP0169: FetchContent_Populate with a declared name is deprecated in 3.28+
if(POLICY CMP0169)
    cmake_policy(SET CMP0169 OLD)
endif()

# --- FetchContent ---
include(FetchContent)

# GLFW 3.4 — has cmake_minimum_required(3.4...3.28), works with CMake 4.x
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# GLAD (OpenGL 4.6 Core)
# Set options BEFORE FetchContent_MakeAvailable so glad's CMakeLists.txt
# picks them up. CMAKE_POLICY_VERSION_MINIMUM=3.5 (set above) allows
# glad's old cmake_minimum_required(2.8) to run without errors.
FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG        v0.1.36
)
set(GLAD_PROFILE  "core"   CACHE STRING "" FORCE)
set(GLAD_API      "gl=4.6" CACHE STRING "" FORCE)
set(GLAD_GENERATOR "c"     CACHE STRING "" FORCE)
set(GLAD_EXTENSIONS ""     CACHE STRING "" FORCE)
set(GLAD_NO_LOADER OFF     CACHE BOOL   "" FORCE)
FetchContent_MakeAvailable(glad)
# GLAD's CMakeLists.txt generates the source and creates a 'glad' target

# GLM 1.0.1 — header-only; use Populate to skip its old CMakeLists.txt
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
)
FetchContent_GetProperties(glm)
if(NOT glm_POPULATED)
    FetchContent_Populate(glm)
endif()
# GLM is header-only — just expose the include path
add_library(glm INTERFACE)
target_include_directories(glm INTERFACE ${glm_SOURCE_DIR})

# Dear ImGui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.90.4
)
FetchContent_MakeAvailable(imgui)

# --- ImGui library target ---
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui PUBLIC glfw)

# --- Source files ---
set(SOURCES
    src/main.cpp
    src/shader.cpp
    src/camera.cpp
    src/physics.cpp
    src/particle_system.cpp
    src/renderer.cpp
    src/imgui_layer.cpp
)

add_executable(RT-Gravity ${SOURCES})

# Copy shaders to build dir
add_custom_command(TARGET RT-Gravity POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:RT-Gravity>/shaders
)

target_include_directories(RT-Gravity PRIVATE
    src
    ${glm_SOURCE_DIR}
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(RT-Gravity PRIVATE
    glfw
    glad
    glm
    imgui
)

# Prevent GLFW from auto-including <GL/gl.h> — glad provides OpenGL headers
target_compile_definitions(RT-Gravity PRIVATE GLFW_INCLUDE_NONE)
target_compile_definitions(imgui        PUBLIC  GLFW_INCLUDE_NONE)

if(MSVC)
    target_compile_options(RT-Gravity PRIVATE /O2 /arch:AVX2 /openmp)
else()
    target_compile_options(RT-Gravity PRIVATE -O3 -march=native -fopenmp)
    target_link_options(RT-Gravity PRIVATE -fopenmp)
endif()

# Windows: link OpenGL
if(WIN32)
    target_link_libraries(RT-Gravity PRIVATE opengl32)
elseif(UNIX AND NOT APPLE)
    target_link_libraries(RT-Gravity PRIVATE GL dl)
elseif(APPLE)
    find_library(OpenGL_LIBRARY OpenGL)
    target_link_libraries(RT-Gravity PRIVATE ${OpenGL_LIBRARY})
endif()
