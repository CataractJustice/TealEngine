# Resource Management

Managers in `ResourceManagment/`:

- `TextureManager`
- `ModelsManager`
- `ShadersManager`
- `MaterialsManager`
- `FontManager`
- `ResourceManager` (base)

Shaders loaded from `ShaderSource`. Models loaded via Kirino `ObjLoad`. Textures via stb (in libs).

## Limitations

- Asset hot-reload not implemented.
- No asset packaging/compression.
