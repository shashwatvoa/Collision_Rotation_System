# Architecture and Runtime Flow

This document describes the current executable path and separate prototypes in the repository.

## High-level structure

The active application has four cooperating areas:

1. **Application orchestration** in `main.cpp`: initializes platform and rendering systems, owns the main simulation containers, advances fixed-step physics, draws the scene, and builds the ImGui interface.
2. **Simulation model** in `Sphere.h/.cpp`: stores each sphere's physical state and performs integration and collision response.
3. **Rendering** in `Sphere.cpp`, `Ground.cpp`, `shaderClass.h`, and the GLSL files: creates OpenGL buffers, uploads uniforms, and issues draw calls.
4. **Input and camera** in `Camara.cpp` and `Callback.cpp`: handles free-camera movement, mouse look, zoom, framebuffer resizing, and cursor/UI mode changes.

Perlin noise, Marching Cubes, terrain collision, and the box contact-manifold files are adjacent code areas, not active components of the current main loop.

## Startup sequence

The current `main()`:

1. Creates one initial sphere at a high Y coordinate with positive X velocity.
2. Creates five additional initial spheres with positions and velocities assigned in a loop.
3. Initializes GLFW and requests an OpenGL 3.3 core-profile context.
4. Creates the application window and makes its context current.
5. Registers framebuffer-size, cursor-position, and scroll callbacks; initially captures the cursor.
6. Loads OpenGL entry points through GLAD.
7. Enables depth testing, configures blending, and disables face culling.
8. Loads `default.vert` and `default.frag` through the Shader helper.
9. Generates the sphere buffers and ground buffers/texture.
10. Creates the Dear ImGui context and initializes its GLFW and OpenGL3 backends.
11. Enters the application loop.

The code does not check the return value of `glfwInit()`. It explicitly checks window creation and GLAD loading.

## Main loop

Each frame:

1. Reads the GLFW clock and computes `deltaTime`.
2. Processes keyboard input.
3. Clears color and depth buffers.
4. Builds projection and view matrices and uploads them to the shader.
5. Adds frame time to the physics accumulator.
6. While the accumulator contains at least one fixed step, calls `updateAllSpherePhysics(spheres, fixedDT)` unless paused, then subtracts one step.
7. Draws the ground in line mode with a cyan wireframe color.
8. Binds the grid texture and draws every sphere.
9. Handles the Tab cursor-mode toggle.
10. Starts a new ImGui frame and draws creation, manager, and inspector windows.
11. Renders ImGui, swaps buffers, and polls events.

The fixed physics step is `1/60` seconds. The accumulator allows a rendered frame to contain zero, one, or multiple physics updates. Rendering is not locked to 60 FPS.

## Runtime state ownership

| State | Purpose |
|---|---|
| `std::vector<SphereState> spheres` | Simulation bodies |
| `std::vector<int> sphereIds` | Stable UI identity corresponding by index to each body |
| `sphereInspectorOpen` | Inspector visibility by ID |
| `nextSphereId` | Monotonically increasing ID allocator |
| `paused` | Stops physics stepping while rendering and UI continue |
| `spawnPos`, `spawnVel` | New sphere linear initial state |
| `spawnOrientation`, `spawnAngularVelocity` | New sphere rotational initial state |
| `spawnRadius`, `spawnMass` | New sphere physical properties |

The manager iterates the sphere vector and uses ImGui `PushID`/`PopID` to keep row widgets distinct. Inspectors read live state from the sphere objects.

## Rendering data flow

The sphere mesh is generated once and shared by all sphere instances. Each instance supplies a model matrix derived from position and orientation. The same VAO, VBO and EBO are reused for each draw.

The ground is also created once. Its grid texture is loaded from `Textures/Grid.png`. The vertex shader transforms the vertex using:

`clipPosition = projection * view * model * vertexPosition`

The fragment shader selects either the sampled texture or the supplied wireframe color using `useTexture`.

## Secondary code areas

### Perlin/Marching-Cubes terrain

`MarchingCubes` samples a Perlin-based scalar field and converts grid cells into triangles using lookup tables. It is not instantiated in `main.cpp`.

### Terrain collision prototype

`Physics.cpp` computes the closest point on a triangle, tests sphere/triangle overlap, corrects penetration, and reflects inward velocity. It has its own compact `SphereState` and terrain interface in `Physics.h`, distinct from the active sphere state in `Sphere.h`.

### Box collision/contact-manifold prototype

`Mainfold.cpp` builds a manifold from a SAT result by selecting reference and incident faces, clipping the incident polygon, and retaining points behind the reference plane. Its headers refer to additional types and helpers such as `RigidBody`, `Contact`, `Face`, `SAT`, `Clipper`, and `CollisionFeature`. These files are not present in the inspected top-level tree and this path is not compiled by the current project file.

## Resource lifecycle

The main function deletes the sphere VAO/VBO/EBO and shuts down ImGui before terminating GLFW. The reviewed loop does not explicitly delete all ground buffers, textures, or the shader program. Consider adding a clear resource owner or explicit cleanup for every generated OpenGL object.

## Suggested dependency direction

- The application layer owns the main loop and coordinates systems.
- Physics code operates on simulation state and does not depend on ImGui.
- Rendering consumes state but does not modify physical values.
- UI requests state changes through small application-level operations.
- Optional terrain and box-collision systems are integrated behind clear interfaces.
