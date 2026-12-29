# Collision Rotation System

A real-time 3D rigid-body simulation and graphics project written in **C++** using **OpenGL 3.3**, **GLFW**, **GLAD**, **GLM**, and **Dear ImGui**.

The current executable focuses on spherical rigid bodies: it integrates linear and angular motion, resolves sphere-to-sphere and sphere-to-boundary contacts, and visualizes the simulation in an interactive 3D window. The repository also contains separate Perlin-noise/Marching-Cubes terrain code and an unfinished collection of box-collision/contact-manifold headers. Those components are documented separately because they are not currently wired into the main application.

> **Build target:** Windows with Visual Studio 2022. The checked-in project uses MSBuild (`Voxel_Physics_Engine.vcxproj`) and expects the dependency layout described below.

## Screenshots
<p align="center"><img src="Project_images/Img%201.png" width="420" alt="Physics simulation view"></p>
<p align="center"><img src="Project_images/Img%204.png" width="420" alt="Sphere manager interface"></p>
<p align="center"><img src="Project_images/Img%203.png" width="420" alt="Live sphere inspector"></p>

## Implemented features

- Multiple spherical bodies, including bodies created at runtime through ImGui.
- Initial position, linear velocity, radius, mass, quaternion orientation, and angular velocity.
- Fixed-step physics updates at 60 Hz, driven by a frame-time accumulator.
- Gravity, floor and four side-wall contacts, restitution, friction impulses, and angular response.
- Sphere-to-sphere overlap detection, positional correction, normal impulses, and friction impulses.
- Quaternion-based orientation integration and angular damping.
- A sleep timer for low-motion spheres.
- Textured sphere rendering, a wireframe enclosure, free-camera controls, and live ImGui inspectors.

## Technology

| Component | Role |
|---|---|
| C++ | Simulation and application code |
| OpenGL 3.3 Core | Rendering |
| GLFW | Window and input |
| GLAD | OpenGL function loading |
| GLM | Vector, matrix, and quaternion mathematics |
| Dear ImGui | Runtime controls and inspectors |
| stb_image | Grid texture loading |
| Visual Studio 2022 / MSVC v143 | Windows build system |

## Build and run

See [docs/BUILD.md](docs/BUILD.md) for dependency and Visual Studio setup.

```bash
git clone https://github.com/shashwatvoa/Collision_Rotation_System.git
cd Collision_Rotation_System
```

Open `Physics_Engine.sln` in Visual Studio 2022, select **Debug** or **Release** and **x64**, verify the GLFW library is present for that architecture, build the solution, and run it. The application loads `default.vert`, `default.frag`, and `Textures/Grid.png` through relative paths. Use the repository root as the debugger working directory.

## Using the simulation

### Create Sphere
Enter position, linear velocity, radius, mass, quaternion orientation (W, X, Y, Z), and angular velocity (radians/second), then choose **Spawn Sphere**. Non-positive radius and mass values are replaced by a small positive value. The quaternion is normalized; a near-zero quaternion falls back to identity.

### Sphere Manager
The manager lists sphere IDs and positions. **Inspect** opens a live inspector for a body. The manager also provides **Close All Inspectors**, **Clear All Spheres**, and **Pause Simulation / Resume Simulation**. The inspector shows position, velocity, speed, orientation, angular velocity, mass, radius, inertia, inverse inertia, sleeping state, and sleep timer.

The **Show Velocity** and **Show Normals** checkboxes currently only change UI state; they are not connected to a drawing routine.

### Controls

| Input | Action |
|---|---|
| Tab | Toggle camera mode and UI interaction mode |
| Mouse movement | Look around in camera mode |
| W / A / S / D | Move camera |
| Mouse wheel | Change field of view |
| Esc | Close application |

Camera translation currently uses a constant per-frame increment rather than frame delta time.

## Repository structure

| File or directory | Responsibility |
|---|---|
| `main.cpp` | Entry point, initialization, render loop, initial bodies, runtime creation, ImGui |
| `Sphere.h/.cpp` | Active sphere state, mesh generation, rendering, integration and collision response |
| `Ground.h/.cpp` | Ground/enclosure mesh, grid texture loading and rendering |
| `Camara.h/.cpp` | Free camera, mouse look, keyboard movement and zoom |
| `Callback.h/.cpp` | GLFW framebuffer resize callback |
| `shaderClass.h` | Shader loading, compilation/linking and uniform helpers |
| `default.vert`, `default.frag` | GLSL shaders |
| `Perlin.h/.cpp` | Seeded Perlin-noise utility |
| `MarchingCubes.h/.cpp`, `MarchingTables.h` | Scalar-field isosurface triangulation |
| `Physics.h/.cpp` | Separate sphere-versus-triangle terrain collision prototype |
| `Mainfold.h/.cpp` | Contact-manifold prototype for a separate box/rigid-body system |
| `Libraries/` | Vendored GLFW, GLAD, GLM and stb headers/libraries |
| `imgui/` | Dear ImGui core and GLFW/OpenGL3 backends |
| `Textures/` | Grid texture |
| `Project_images/` | Screenshots |
| `Physics_Engine.sln` | Visual Studio solution |
| `Voxel_Physics_Engine.vcxproj` | MSBuild project configuration |

Legacy filenames such as `Camara`, `Mainfold`, and `Voxel_Physics_Engine` are retained here to match the source tree.

## Physics overview

The active `SphereState` stores position and linear velocity, a quaternion orientation, angular velocity, mass, radius, scalar inertia and inverse inertia, and sleeping state. Gravity is `(0, -9.81, 0)`. The code initializes solid-sphere inertia with `I = (2/5) m r^2`.

See [docs/PHYSICS.md](docs/PHYSICS.md) for the integration order, collision response and solver notes.

## Additional geometry code

Perlin noise and Marching Cubes form a separate terrain/geometry subsystem. The main application does not currently construct or render this terrain. The separate `Physics.cpp` contains sphere/triangle collision code, but it is not listed as a compilation unit in the current Visual Studio project.

See [docs/TERRAIN.md](docs/TERRAIN.md).

## Known limitations

- Sphere-pair detection is a pairwise O(n²) pass with no broad phase.
- The sphere mesh is created at radius 1 and the current render transform does not scale it by each body's physical radius.
- The viewport changes on resize, but the projection aspect ratio uses fixed startup dimensions.
- The Show Velocity and Show Normals toggles are not connected to debug drawing.
- The terrain source files and box manifold prototype are not integrated into the current project target.
- Some declarations in `Sphere.h` are legacy names and do not match the active implementation names.
- No license file was found in the inspected repository tree.

See [docs/KNOWN_LIMITATIONS.md](docs/KNOWN_LIMITATIONS.md).

## Documentation

- [Architecture and runtime flow](docs/ARCHITECTURE.md)
- [Physics and collision response](docs/PHYSICS.md)
- [Rendering, camera and interface](docs/RENDERING_AND_UI.md)
- [Perlin noise and Marching Cubes](docs/TERRAIN.md)
- [Build and dependencies](docs/BUILD.md)
- [Known limitations and roadmap](docs/KNOWN_LIMITATIONS.md)

## Contributing

Create a focused branch, keep changes scoped, build and test locally, and describe validation plus known limitations in the pull request. For physics changes, include reproducible initial conditions and expected outcomes.
