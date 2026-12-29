# Build and Run

## Current build configuration

The repository contains a Visual Studio solution and MSBuild C++ project:

- `Physics_Engine.sln`
- `Voxel_Physics_Engine.vcxproj`

The project uses MSVC toolset v143 and targets Windows SDK 10.0. It defines Debug/Release configurations for Win32 and x64. The recommended configuration is **x64**.

No CMake build configuration is present in the inspected repository.

## Requirements

- Windows 10 or later.
- Visual Studio 2022.
- **Desktop development with C++** workload.
- Windows SDK compatible with the project target.
- GPU/driver supporting OpenGL 3.3 or newer.
- GLFW library file matching the selected project architecture.

The repository vendors headers under `Libraries/include` and libraries under `Libraries/lib`. Its dependency tree includes GLFW, GLAD, GLM, stb and a `lib` directory. The project adds `Libraries/include` and `Libraries/lib` to the include and library search paths and adds `imgui` to the include path.

Linker settings include `glfw3.lib` and `opengl32.lib`. GLAD is compiled from `glad.c`. Dear ImGui core and GLFW/OpenGL3 backends are compiled from `imgui/`. The stb_image implementation is compiled once from `stb.cpp`.

## Clone

```bash
git clone https://github.com/shashwatvoa/Collision_Rotation_System.git
cd Collision_Rotation_System
```

## Open and build

1. Open `Physics_Engine.sln` in Visual Studio 2022.
2. Select **Debug** or **Release** and **x64**.
3. Confirm source and include paths resolve in Solution Explorer.
4. Verify the GLFW binary exists in the configured library path and matches x64.
5. Choose **Build > Build Solution**.
6. Run with **Debug > Start Without Debugging**.

## Runtime working directory

The application loads assets through relative paths:

- `default.vert`
- `default.frag`
- `Textures/Grid.png`

Set the debugger working directory to the repository root (the directory containing these files), so asset loading does not depend on the executable output directory.

## Source membership caveat

The current project lists `main.cpp`, `Sphere.cpp`, `Ground.cpp`, `Camara.cpp`, `Callback.cpp`, `Perlin.cpp`, `glad.c`, `stb.cpp`, and Dear ImGui implementation files as compile items.

It does **not** list `MarchingCubes.cpp` or `Physics.cpp`. The main application also does not instantiate the terrain system. The box manifold source files are not compile items either, and their referenced helper headers are not present in the inspected top-level tree.

## Troubleshooting

### Shader files cannot be opened
Run from the repository root or set the debugger working directory to that directory. Check exact filename casing.

### Grid texture fails to load
Verify `Textures/Grid.png` exists and the working directory is correct. The loader prints a failure message when stb_image returns null.

### GLFW linker error
Confirm `glfw3.lib` exists in `Libraries/lib`, matches the selected architecture, and the linker uses the configured library directory.

### OpenGL function loading fails
Ensure the GLFW context was created and made current before calling `gladLoadGLLoader`. Verify the graphics driver supports the requested OpenGL version.

### ImGui include errors
The project includes `imgui` in its additional include directories. Confirm the ImGui sources are present and backend headers are reachable.

### Resized window looks distorted
The framebuffer callback updates the viewport, but projection aspect ratio uses compile-time dimensions. Update projection calculation to use the current framebuffer dimensions.
