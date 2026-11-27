# Rendering

## Pipeline

Deferred renderer (`Graphics/DefferedRenderer.cpp`) with G-buffer (color, position, normal, specular, unlit, depth, transparent alpha/normal). Lighting: directional (cascaded shadow maps), point lights, SSAO. Post-processing via `PostProcessComponent`.

## Key Classes

- `Camera`, `Light`, `DirectionLight`, `PointLight`
- `MeshRenderer`, `InstancedRenderer`, `MeshAtlas`
- `Shader`, `ShaderProgram`, `Uniform`
- `ShapesRenderer`
- `Kirino` low-level renderer (VAO, UBO, textures, materials)

## Limitations

- OpenGL only.
- Platform-dependent shadow/SSAO quality.
- No modern bindless/indirect rendering.
