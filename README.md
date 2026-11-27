# TealEngine

TealEngine is an experimental entity-component based game engine written in C++20. It provides a hierarchical `GameNode` tree, a component system, a custom deferred renderer, a 3D physics engine, scene serialization, an ImGui-based editor, and optional networking support. The repository also ships an example launcher (`TealEngineLauncher`) and a small test executable.

## Features

- `GameNode`/`Component` architecture similar to an ECS.
- Node hierarchy with `GameNode`, `GameNode3D`, `GameNodeGUI`, and `SceneNode`.
- Transform hierarchy with matrix-backed position, scale, and rotation.
- Deferred rendering with cascaded directional shadow maps and SSAO.
- Custom 3D physics engine with colliders, rigid bodies, and collision solving.
- Scene and component serialization/deserialization through JSON.
- Property system (`IProp`/`TProp`) for editable and serializable fields.
- Component factory registration through `EXPORT_COMPONENT`.
- ImGui-based editor with property windows, asset browser, material editor, and action history.
- On-the-fly shared library loading for modules.
- Networking primitives (client/host, network dictionary, network IDs).
- Resource management for textures, models, shaders, materials, and fonts.
- `Kirino` rendering abstraction layer (OpenGL/VBO/UBO/shaders).
- Billboard and inverse kinematics components.

## Repository Layout

| Directory | Purpose |
|---|---|
| `Components/` | Built-in components (Billboard, inverse kinematics). |
| `Editor/` | Editor UI, camera controller, actions, undo/redo. |
| `FileSystem/` | File and directory helpers. |
| `GameNode/` | Node hierarchy, transforms, components, properties, factory. |
| `Graphics/` | Renderer, camera, lights, meshes, post-processing, shapes. |
| `Kirino/` | Low-level rendering and shader/material utilities. |
| `Math/` | Noise, interpolation, linear algebra helpers. |
| `Network/` | Client/host, connections, network dictionary. |
| `Physics/` | Colliders, bodies, collision checks and solver. |
| `ResourceManagment/` | Texture, model, shader, material, font managers. |
| `System/` | Input, logging, profiling, threading, DLL loading. |
| `Tests/` | Engine tests. |
| `Documentation/` | Component and GameNode documentation. |

## Build

Dependencies (Linux):

```
cmake libglu1-mesa libglu1-mesa-dev xorg-dev glew glfw
```

Build with CMake:

```bash
mkdir -p build-linux && cd build-linux
cmake ..
make -j
```

The CMake project defines:

- `TealEngine` (shared library)
- `TealEngineLauncher` (executable, links the engine)
- `TealEngineTests` (test executable)
- `Kirino` (shared rendering library)

C++ standard is C++20. The build enables AddressSanitizer on non-MinGW compilers.

Windows builds are supported through MinGW (see `build-mingw`); the repository includes prebuilt Windows DLLs for convenience.

## Run

```bash
./TealEngineLauncher
```

The launcher initializes `Core`, runs the main loop at 60 FPS, and shuts down on window close. Project settings are read from `settings.json` (title, resources path, scene file).

## Documentation

- [Component](Documentation/Component.md)
- [GameNode](Documentation/GameNode.md)
- [Physics](Documentation/Physics.md)
- [Rendering](Documentation/Rendering.md)
- [Networking](Documentation/Networking.md)
- [Editor](Documentation/Editor.md)
- [Resources](Documentation/Resources.md)

## Known Limitations and Unfinished Features

The engine is a work in progress. The following are incomplete, broken, or only partially implemented:

- Networking is only partially wired up. `Core::hostServer()` and `Core::connectToServer()` are commented out in `Core.h`, and client/host callbacks are declared but not fully integrated into the editor/runtime flow.
- Only a small set of built-in components ships with the engine (`Billboard`, inverse kinematics). Most gameplay functionality must be implemented by the user.
- `ModulesCMakeLists.txt` is empty; on-the-fly module loading exists at the C++ level but is not wired into the build system by default.
- The physics engine is custom and limited; collision coverage depends on the implemented collider pairs in `Physics/CollisionChecks/`.
- Deferred renderer and post-processing features (SSAO, cascaded shadows) are implemented but may be fragile and platform-dependent.
- Editor undo/redo covers node/component/property operations only; broader engine state is not transactional.
- Tests are minimal and may not cover rendering or networking paths.
- Linux build uses AddressSanitizer, which may affect performance; release builds are not configured.
- Some APIs retain legacy misspelled names as compatibility aliases (`addChilds`, `getChilds`, etc.); prefer the correctly spelled versions.
- The repository contains large binary artifacts and build directories that are not part of the source tree's intended distribution.

## License

Third-party libraries (GLFW, FreeType, ENet, GLEW, ImGui, nlohmann/json) retain their own licenses. See `libs/` for details.
