# Rendering, Camera, and User Interface

## OpenGL context

The application uses GLFW to request an OpenGL 3.3 core-profile context. GLAD loads OpenGL entry points after the context is made current. Depth testing is enabled; face culling is disabled. Dear ImGui is initialized with its GLFW and OpenGL3 backends using GLSL version string `#version 330`.

## Shader pipeline

### Vertex shader

`default.vert` receives vertex position at location 0 and texture coordinates at location 1. It forwards the texture coordinate and transforms the vertex:

`gl_Position = projection * view * model * vec4(aPos, 1.0)`

### Fragment shader

`default.frag` uses three uniforms: `useTexture`, `texture1`, and `wireframeColor`.

- If `useTexture` is true, it samples `texture1`.
- Otherwise it writes `wireframeColor` as an opaque color.

The `Shader` helper in `shaderClass.h` loads source files, compiles vertex and fragment shaders, links a program, reports compile/link errors, and exposes setters for scalar, vector, and matrix uniforms.

## Sphere geometry

`createSphere()` produces a UV sphere from configurable sector and stack counts. The active application requests 36 sectors and 18 stacks. Each vertex stores eight floats: position (3), normal (3), and texture coordinate (2). One VAO/VBO/EBO set is shared by all sphere instances.

`renderSphere()` builds a model matrix from body translation and quaternion orientation, uploads it, and issues an indexed triangle draw. **The current render transform does not scale by `SphereState::radius`.** The mesh is generated at radius 1, so different physical radii currently do not produce different rendered sizes.

## Ground geometry and texture

`createGround()` builds a rectangular multi-face enclosure from position and UV data, then loads `Textures/Grid.png` with stb_image. The main loop draws it in line polygon mode with `useTexture = false` and a cyan wireframe color.

The sphere pass binds the grid texture to texture unit 0 and enables texture sampling. The ground vertex layout stores five floats per vertex: position (3) and UV (2). The texture loader handles RGB and RGBA images and logs a message when loading fails.

## Camera and input

The camera stores position, front, and up vectors. Mouse movement updates yaw and pitch; pitch is clamped to avoid flipping. The view matrix is built with `glm::lookAt`.

| Input | Behavior |
|---|---|
| W | Move forward |
| S | Move backward |
| A | Move left |
| D | Move right |
| Mouse | Adjust yaw/pitch |
| Scroll wheel | Change field of view |
| Esc | Request window close |
| Tab | Toggle cursor capture and UI interaction |

In UI mode, mouse-look and WASD movement are disabled. The field of view is clamped between 1 and 45 degrees. Camera translation uses a constant `0.1` increment per processed frame and is therefore frame-rate dependent.

## ImGui windows

### Create Sphere
The form edits position, linear velocity, radius, mass, quaternion orientation and angular velocity. On spawn, the quaternion is normalized (or replaced by identity if nearly zero), `initSphere()` is called, and the body plus a stable integer ID are appended to the application vectors.

### Sphere Manager
The manager lists each sphere ID and position. It can open/close individual inspectors, close all inspectors, clear all spheres, and pause/resume the simulation. It also displays camera position and contains **Show Velocity** and **Show Normals** checkboxes. Those booleans are not consumed by a renderer in the inspected main loop, so they currently have no visual effect.

### Sphere Inspector
Each inspector is keyed by a stable ID and reads live data from the sphere. It displays position, velocity and speed; quaternion orientation; angular velocity; mass, radius, inertia and inverse inertia; sleeping state and sleep timer.

## Resize handling

The framebuffer callback calls `glViewport(0, 0, width, height)`. However, the projection matrix in the main loop uses fixed `SCR_WIDTH / SCR_HEIGHT` constants. The viewport changes on resize while the projection aspect ratio remains at the original ratio. Query the framebuffer size or store it from the callback to keep the projection correct.

## Cleanup

ImGui backends and context are shut down and GLFW is terminated. The main function deletes the sphere VAO/VBO/EBO. It does not visibly delete all ground buffers, textures, or the shader program. Explicit cleanup or RAII wrappers would make the GL resource lifecycle complete.
