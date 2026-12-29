Currently under development
# Perlin Noise, Marching Cubes, and Terrain Collision

This document covers secondary geometry and physics code. It is not part of the active sphere simulation loop in `main.cpp`.

## Perlin noise

`Perlin` builds a permutation vector from integers 0 through 255, shuffles it using a seeded standard random engine, and duplicates the permutation data to simplify wrapped lookups.

The noise function:

1. Splits the input into integer lattice coordinates and fractional offsets.
2. Uses the quintic fade curve `6t^5 - 15t^4 + 10t^3` to smooth interpolation.
3. Selects gradient directions from hashed lattice values.
4. Interpolates the eight surrounding gradient contributions in 3D.

The constructor defaults to seed 227. `MarchingCubes.cpp` creates a static Perlin generator with seed 42. The public method is named `noice()` in the current source; the spelling is retained here to match the current API.

## Density field

The Marching-Cubes class takes dimensions `sizeX`, `sizeY`, and `sizeZ`. Its sample function evaluates Perlin noise across X/Z to obtain a height and returns:

`density(x, y, z) = y - height(x, z)`

The isosurface threshold is initialized to zero, resulting in a height-like surface over the X/Z plane.

## Marching Cubes

For each grid cell, the implementation:

1. Samples the scalar field at the eight cube corners.
2. Builds an 8-bit case index by comparing corner values with the isolevel.
3. Uses `edgeTable[caseIndex]` to identify intersected edges.
4. Interpolates crossing positions along active edges.
5. Uses `triTable[caseIndex]` to emit triangles.
6. Appends positions to both a triangle vector and a packed vertex array.

The lookup data has 256 edge cases and a 256-by-16 triangle table. Edge interpolation is linear:

`t = (isoLevel - value1) / (value2 - value1)`

`point = p1 + t * (p2 - p1)`

Generation clears previous mesh and triangle data before rebuilding.

## GPU upload and draw

`uploadMesh()` creates a VAO/VBO, uploads the packed position array, and configures location 0 as a three-component position. `render()` issues a non-indexed triangle draw using the packed vertex count. The class does not configure a dedicated shader/material; it relies on caller OpenGL state.

## Terrain collision prototype

`Physics.cpp` contains a separate triangle-collision routine:

- `closestPointTriangle()` classifies the closest point into vertex, edge, or face regions using dot products and barycentric-region tests.
- `collideSphereTriangle()` compares squared distance with the sphere radius squared.
- If penetrating, the sphere center is pushed along the contact normal by the penetration depth.
- If velocity points into the normal, it is reflected and scaled by 0.7.
- `collideSphereTerrain()` tests every terrain triangle.
- The terrain update applies gravity, integrates position, then performs three collision passes.

This is a simple prototype. It does not calculate frictional or rotational response and is different from the rotational sphere-sphere solver in `Sphere.cpp`.

The terrain `SphereState` is separately declared in `Physics.h` and contains only position, velocity, and radius. It is not the active state type from `Sphere.h`.

## Integration status

The terrain code is not constructed or rendered by `main.cpp`. The current Visual Studio project lists `Perlin.cpp`, but does not list `MarchingCubes.cpp` or `Physics.cpp` as compile items.

Before integrating this subsystem:

1. Add required source files to the Visual Studio project.
2. Resolve the separate `SphereState` and `Triangle` definitions to avoid collisions when combined in one target.
3. Reconcile `generateDensity()` in the header with the implementation; density is currently sampled from `generateMesh()`.
4. Define the render shader, draw state, and resource lifecycle for terrain.
5. Add a reproducible terrain-generation and sphere-contact test.
