# Physics

TealEngine ships a custom 3D physics engine.

## Core Types

- `PhysicsScene`: owns bodies and colliders and drives simulation.
- `RigidBody`: dynamic body with mass, velocity, forces.
- `NonKinetikBody`: kinematic/static body.
- `Collider` subclasses: `BoxCollider`, `SphereCollider`, `AABC`, `AAPlaneCollider`, `HeightCollider`, `TilesCollider`, `ScalarFieldCollider`.
- `Collision`: result of a collision check.
- `PhysicMaterial`: friction/restitution properties.

## Collision Checks

Pairwise checks live in `Physics/CollisionChecks/` (Box-Box, Box-Sphere, Sphere-Sphere, Sphere-HeightMap, Box-HeightMap, Sphere-ScalarField, Box-ScalarField, AABC-HeightMap, Any-Tiles). Not all pairs are implemented; missing combinations fall back to no collision.

## Limitations

- Custom solver; not production-grade.
- Incomplete collider pair coverage.
- No continuous collision detection.
