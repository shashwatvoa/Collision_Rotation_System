# Sphere Physics and Collision Response

This guide covers the active sphere implementation in `Sphere.h` and `Sphere.cpp`. The separate triangle-terrain prototype is described in [TERRAIN.md](TERRAIN.md).

## Sphere state

The active `SphereState` contains:

| Field | Meaning |
|---|---|
| `position` | World-space center |
| `velocity` | Linear velocity |
| `mass` | Body mass |
| `radius` | Sphere radius |
| `angularVelocity` | Angular velocity vector in radians/second |
| `orientation` | GLM quaternion in W, X, Y, Z component order |
| `inertia` | Scalar moment of inertia |
| `invInertia` | Reciprocal scalar inertia |
| `isSleeping` | Whether integration is skipped |
| `sleepTimer` | Time spent below sleep thresholds |

Gravity is `g = (0, -9.81, 0)`.

The implementation uses the solid-sphere moment of inertia:

`I = (2/5) m r^2`

`I_inverse = 1 / I`

`initSphere()` computes these values. The UI prevents non-positive mass/radius on runtime creation, but other callers should enforce the same invariant.

## Linear integration

For each active sphere, the update applies semi-implicit Euler integration:

`v(t + dt) = v(t) + g * dt`

`x(t + dt) = x(t) + v(t + dt) * dt`

Velocity is updated before position. The main loop supplies a fixed `dt = 1/60 s`.

## Quaternion rotation integration

Angular velocity is converted to a pure quaternion:

`omega_q = (0, omega_x, omega_y, omega_z)`

The derivative is computed as:

`q_dot = 0.5 * q * omega_q`

Then:

`q_next = normalize(q + q_dot * dt)`

Normalization prevents numerical drift from changing the quaternion's length. This is a first-order explicit integration scheme.

## Boundary contacts

The solver constrains sphere centers to remain inside:

- Floor: `y = 0`
- X walls: `x = -50` and `x = 50`
- Z walls: `z = -50` and `z = 50`

When a sphere crosses a boundary, its center is moved back by the penetration distance. A contact point is estimated at the sphere surface.

The static-plane contact routine uses contact-point velocity:

`v_contact = v_linear + omega × r`

where `r` runs from the sphere center to the contact point.

If the contact point is moving into the plane, the routine applies a normal impulse. The current boundary routine uses a simplified scalar-mass calculation. It then estimates tangential velocity and applies a friction impulse, clamped by:

`|J_t| <= friction * J_n`

The hard-coded values are restitution `0.5`, floor friction `0.6`, and wall friction `0.6`.

## Sphere-to-sphere collision

`resolveSphereCollisionRotation(a, b, restitution, friction)` tests overlap using:

`penetration = radiusA + radiusB - distance(centerA, centerB)`

If penetration is not positive, there is no overlap. The normalized center difference supplies the contact normal. A near-zero center distance returns without resolution because a stable normal cannot be derived from that vector.

### Positional correction

The solver applies a slop and percentage correction:

- Slop: `0.01`
- Correction percentage: `0.8`

The correction is distributed according to inverse mass. This is direct positional correction, not a velocity-based constraint solver.

### Contact-point velocity

The relative contact velocity includes translation and rotation:

`vA_contact = vA + omegaA × rA`

`vB_contact = vB + omegaB × rB`

`vRelative = vA_contact - vB_contact`

The normal component determines whether the bodies are approaching. If they are separating, the normal impulse is skipped.

### Normal impulse

The denominator combines inverse masses and rotational lever-arm terms. The solver applies equal and opposite impulses to linear velocity and corresponding angular impulses to both spheres.

The active handler calls the solver with restitution `0.8` and friction `1.0`.

### Friction impulse

The tangent direction is estimated from tangential relative velocity. Its effective denominator includes inverse mass and both rotational contributions. The tangent impulse is clamped to:

`-mu * J_n <= J_t <= mu * J_n`

The friction impulse updates both linear and angular velocities.

## Update order

`updateAllSpherePhysics()`:

1. Updates every sphere individually (gravity, boundary collision, rotation, damping and sleep logic).
2. Iterates unique pairs `(i, j)` with `j > i`.
3. Calls `handleSphereCollision()` for each pair.
4. Wakes both bodies and resets sleep timers when the collision resolver reports an overlap.

The pairwise pass is O(n²). There is no broad-phase spatial structure.

## Damping and sleep

After rotation integration, linear and angular velocities are multiplied by:

`damping = pow(0.995, dt * 60)`

A sphere accumulates sleep time when both linear and angular speeds are below `0.05`. After `1.0 s` under both thresholds, it is marked sleeping and both velocities are zeroed. A collision wakes both participating spheres.

## Implementation notes

- Sphere inertia is scalar. It is suitable for an ideal sphere but not an arbitrary oriented rigid body.
- Boundary contact uses a simplified impulse denominator and should be reviewed for higher-fidelity contact dynamics.
- Sphere-sphere response uses one estimated contact point and direct positional correction, not an iterative multi-contact constraint solver.
- Each pair is processed once per fixed step. Dense stacks or simultaneous impacts may require iterative passes.
- `SphereState` is shared by graphics and simulation; a future design could separate physical state from render transforms.
- `Sphere.h` includes legacy declarations such as `checkSphereCollisionRotation`, `resolveSphereCollision`, and `resolveSphereVelocity`. The active implemented path uses `resolveSphereCollisionRotation`, `handleSphereCollision`, and `updateAllSpherePhysics`. Keep declarations and definitions synchronized.
- The inverse-mass calculations assume positive mass.
