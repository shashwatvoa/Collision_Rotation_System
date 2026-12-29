# Known Limitations and Suggested Roadmap

These observations come from inspecting the current source and project configuration. They are not claims that the project has passed a complete runtime or physics validation suite.

## Current implementation gaps

### 1. Rendered radius does not match physical radius

The sphere mesh is generated once at radius 1.0. `renderSphere()` applies translation and quaternion rotation but does not scale by `SphereState::radius`. The simulation uses radius for collision and inertia, so configured radii currently do not produce corresponding visual sizes.

**Suggested fix:** add a uniform scale based on `state.radius` to the model transform and verify with two bodies of different radii.

### 2. Boundary contact is simplified

The plane contact impulse uses a simplified mass/inertia denominator. It should be checked against analytical cases, especially off-center friction contacts.

**Suggested fix:** calculate the complete effective-mass denominator for normal and tangent directions; test head-on and oblique impacts; verify momentum and energy trends under different restitution/friction values.

### 3. Sphere-pair solver is single-pass and O(n²)

Every unique pair is checked once per physics step. Dense scenes may be expensive and may leave overlap after multi-body contacts.

**Suggested fix:** add repeated solver iterations and, if body counts justify it, a broad-phase structure such as a uniform grid or sweep-and-prune.

### 4. Projection uses a fixed aspect ratio

The viewport resizes, but the projection matrix continues to use the original 1000/800 ratio.

**Suggested fix:** store framebuffer dimensions in the resize callback and recalculate projection using the live aspect ratio.

### 5. Camera translation is frame-rate dependent

WASD movement uses a constant step per processed frame.

**Suggested fix:** multiply camera speed by frame `deltaTime`.

### 6. UI toggles are not implemented visually

The Show Velocity and Show Normals checkboxes only update booleans.

**Suggested fix:** add line/arrow rendering for velocity and normal vectors, or remove the controls until implemented.

### 7. OpenGL cleanup is incomplete

The main function deletes sphere buffers but does not visibly delete every ground buffer, texture, or shader program.

**Suggested fix:** use RAII wrappers or centralize resource creation and destruction.

## Separate and incomplete code areas

### Terrain and triangle physics

- Marching Cubes is not used by the main executable.
- The project file does not compile `MarchingCubes.cpp` or `Physics.cpp`.
- `MarchingCubes.h` declares `generateDensity()`, but no matching definition appears in the inspected implementation.
- Terrain physics has a separate minimal `SphereState`, distinct from the active sphere state.

### Box rigid-body manifold

- `Mainfold.cpp` depends on `Clipper.h`, `CollisionFeature.h`, and types included through `RigidBody.h`, `Contact.h`, `Face.h`, and `SAT.h`.
- These dependencies are not present in the inspected repository tree.
- The manifold files are not compile items in the current Visual Studio project.
- `Mainfold.h` contains both `pointCount` and `contactCount`; inspect whether both are necessary and consistently updated by `Clear()` and `AddContact()`.

### Legacy interfaces and files

- `Sphere.h` exposes collision declarations that do not all have matching definitions in the active implementation.
- `GUILine.h` currently contains only `#pragma once`.
- Names such as `Camara`, `Mainfold`, and `noice` are misspelled but currently part of source/API naming.

## Recommended implementation order

1. Correct sphere visual scaling so render size matches physical radius.
2. Fix resize-aware projection.
3. Add a small physics test harness for free fall, floor/wall bounce, sphere collisions, friction, spin transfer, sleeping and waking.
4. Improve and validate contact effective-mass calculations.
5. Wire velocity/normal visualization controls to debug drawing.
6. Separate physics state from rendering state and keep the solver independent from OpenGL/ImGui.
7. Integrate terrain as a separate feature after resolving types, project membership, materials and tests.
8. Decide whether the box SAT/manifold prototype belongs here; restore missing dependencies or move it to a separate experimental module.

## Validation checklist

- [ ] Build Debug x64 in Visual Studio 2022.
- [ ] Build Release x64 in Visual Studio 2022.
- [ ] Launch from the repository root.
- [ ] Spawn spheres with multiple radii and masses.
- [ ] Verify rendered sizes match configured radii.
- [ ] Verify gravity and floor/wall contacts.
- [ ] Verify head-on and glancing sphere collisions.
- [ ] Verify angular velocity and orientation.
- [ ] Verify sleep and collision wake-up.
- [ ] Resize window and inspect projection.
- [ ] Verify clean OpenGL resource shutdown.
- [ ] Test each optional subsystem independently before integration.
