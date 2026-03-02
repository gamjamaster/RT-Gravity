@echo off
echo ============================================================
echo  RT-Gravity -- Build Script (Windows)
echo ============================================================

:: Check for cmake
where cmake >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo ERROR: cmake not found in PATH.
    echo Install CMake from https://cmake.org/download/
    pause & exit /b 1
)

:: Wipe stale cache to avoid generator mismatch errors
if exist build\CMakeCache.txt (
    echo Removing stale CMakeCache.txt...
    del /f /q build\CMakeCache.txt
)
if exist build\CMakeFiles (
    rmdir /s /q build\CMakeFiles
)

:: ---------------------------------------------------------------------------
:: Configure via CMakePresets.json
:: CMAKE_POLICY_VERSION_MINIMUM=3.5 is set inside the preset (CMakePresets.json)
:: and is never subject to command-line dot-parsing quirks.
:: ---------------------------------------------------------------------------
echo [1/2] Configuring...

cmake --preset windows-vs2022
if %ERRORLEVEL% equ 0 goto :build

echo Visual Studio 2022 preset failed, trying Ninja preset...
cmake --preset windows-ninja
if %ERRORLEVEL% neq 0 (
    echo CMake configure FAILED.
    pause & exit /b 1
)
set NINJA_BUILD=1

:build
echo [2/2] Building...
if defined NINJA_BUILD (
    cmake --build --preset windows-ninja-release
) else (
    cmake --build --preset windows-vs2022-release
)
if %ERRORLEVEL% neq 0 (
    echo Build FAILED.
    pause & exit /b 1
)

echo.
echo ============================================================
echo  Build complete!
echo  Executable: build\Release\RT-Gravity.exe   (VS)
echo          or: build\RT-Gravity.exe            (Ninja)
echo ============================================================
pause
