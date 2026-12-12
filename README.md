# Collision Rotation System

A real-time 3D physics and visualization project built with **C++**, **OpenGL**, and **ImGui**. The project models spherical bodies, simulates their linear and rotational motion, and renders the simulation in an interactive 3D environment.

> This repository currently uses a Visual Studio solution and project file. The documented build path below is for Windows with Visual Studio 2022.

## Features

### Sphere simulation
- Create multiple spheres at runtime through the ImGui interface.
- Configure initial position, linear velocity, radius, and mass.
- Set the initial orientation with a quaternion.
- Set angular velocity in radians per second.
- Advance sphere physics using a fixed simulation timestep.

### Collision and rotational physics
The sphere physics interface in `Sphere.h` exposes:
- Sphere-to-sphere collision detection.
- Collision handling and velocity resolution.
- Rotational integration using orientation quaternions.
- Mass, radius, inertia, and inverse inertia properties.
- Sleeping state and sleep timer fields.

### Interactive visualization
- 3D rendering of spheres and the ground.
- Camera movement and zoom controls.
- Dear ImGui panels for creating and managing spheres.
- A separate live inspector for each sphere, showing its physical state.
- Simulation pause and resume controls.

### Additional project components
The repository also contains Perlin noise and Marching Cubes source files. These are part of the wider graphics/physics codebase; the main application currently initializes the sphere simulation and ground rendering.

## Technology stack

- **C++**
- **OpenGL 3.3**
- **GLFW** for window and input management
- **GLAD** for OpenGL function loading
- **GLM** for vector, matrix, and quaternion mathematics
- **Dear ImGui** for the simulation interface
- **stb_image** for image loading
- **Visual Studio 2022** project/solution files

## Repository structure

| Path | Purpose |
|---|---|
| `main.cpp` | Application entry point, render loop, sphere creation and ImGui interface |
| `Sphere.h / Sphere.cpp` | Sphere state, rendering, collision and rotational physics declarations/implementation |
| `Ground.h / Ground.cpp` | Ground geometry and rendering |
| `Camara.h / Camara.cpp` | Camera state and input handling |
| `Callback.h / Callback.cpp` | GLFW callbacks |
| `shaderClass.h` | Shader helper |
| `default.vert / default.frag` | GLSL shaders |
| `Perlin.h / Perlin.cpp` | Perlin noise utilities |
| `MarchingCubes.h / MarchingCubes.cpp` | Marching Cubes implementation |
| `MarchingTables.h` | Marching Cubes lookup tables |
| `imgui/` | Dear ImGui sources and GLFW/OpenGL backends |
| `Libraries/` | Third-party headers and libraries used by the Visual Studio project |
| `Textures/` | Texture assets |
| `Physics_Engine.sln` | Visual Studio solution |
| `Voxel_Physics_Engine.vcxproj` | Visual Studio C++ project |

## Requirements

- Windows 10 or later.
- Visual Studio 2022 with the **Desktop development with C++** workload.
- A graphics driver that supports OpenGL 3.3 or newer.
- The dependency files and library layout expected by the checked-in Visual Studio project.

The project file is configured to look for headers under `Libraries/include`, libraries under `Libraries/lib`, and ImGui headers under `imgui`. It links against `glfw3.lib` and the Windows OpenGL library (`opengl32.lib`). Make sure the expected GLFW library and other dependency files are present for your selected platform/configuration.

## Build and run (Visual Studio)

1. Clone the repository:

   ```bash
   git clone https://bitbucket.org/shashwatvoa/collision_rotation_system.git
   cd collision_rotation_system
   ```

2. Open `Physics_Engine.sln` in Visual Studio 2022.
3. Select **Debug** or **Release** and **x64** from the configuration toolbar.
4. Check that the dependencies are available in the `Libraries` directory and that the GLFW library matches the selected architecture.
5. Build the solution using **Build > Build Solution** (or `Ctrl+Shift+B`).
6. Run the application using **Debug > Start Without Debugging** (or `Ctrl+F5`).

Run the application with its expected working directory set to the project directory so the shader and texture paths can be resolved.

> The repository configuration was inspected to prepare these instructions, but this README change has not been compiled or runtime-tested. Dependency availability and local Visual Studio settings may require adjustment.

## Using the application

1. Launch the application.
2. Use the **Create Sphere** panel to enter the sphere's initial conditions:
   - Position (X, Y, Z)
   - Linear velocity (X, Y, Z)
   - Radius and mass
   - Orientation quaternion (W, X, Y, Z)
   - Angular velocity (rad/s)
3. Select **Spawn Sphere** to add it to the simulation.
4. Open **Sphere Manager** and select **Inspect** next to a sphere to open its live inspector.
5. Use the inspector to view position, velocity, speed, orientation, angular velocity, mass, radius, inertia, inverse inertia, and sleep state.
6. Use **Pause Simulation** / **Resume Simulation** to control the physics update.

### Controls

- **TAB**: Toggle between camera interaction mode and UI interaction mode.
- **Mouse**: Look around when camera mode is active.
- **Mouse scroll**: Adjust camera field of view/zoom.
- **Sphere Manager**: Open individual inspectors, close inspectors, pause/resume, or clear all spheres.

Camera movement keys are handled in `Camara.cpp` / `processInput()`; consult that function for the exact key mapping in your current version.

## Physics notes

The sphere state stores:
- Position and linear velocity as 3D vectors.
- Orientation as a quaternion.
- Angular velocity as a 3D vector measured in radians per second.
- Mass and radius.
- Inertia and inverse inertia.
- Sleeping state and sleep timer.

The declared gravity vector in `Sphere.h` is `(0, -9.81, 0)`. Physics updates are driven by a fixed timestep in the main loop. Refer to `Sphere.cpp` for the implementation details of collision detection, collision response, inertia calculation, and rotational integration.

## Current scope and limitations

- The primary runtime workflow is sphere simulation and visualization.
- The solution and dependency configuration are Windows/Visual Studio oriented.
- This README describes the interfaces and source layout currently visible in the repository; it does not claim that every declared algorithm or UI toggle is complete or validated.
- The project has not yet been documented as a portable CMake build.

## Contributing

Contributions and bug reports are welcome.

1. Create a feature or bug-fix branch.
2. Keep changes focused and include a clear commit message.
3. Build and test locally before opening a pull request.
4. Describe the change, testing performed, and any known limitations in the pull request.

## License

No license file was identified in the repository when this README was prepared. Unless a license is added, the repository should be treated as having no explicit open-source license.
