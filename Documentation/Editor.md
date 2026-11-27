# Editor

ImGui-based editor in `Editor/`.

## Features

- Property windows (`GameNodePropsWindow`, `ComponentsExplorer`)
- Asset browser (`GameAssetsBrowser`)
- Material editor
- Project properties window
- Action history with undo/redo (`ActionList`, `IAction` implementations)
- Selected object outline post-process
- Editor camera controller

## Limitations

- Undo/redo covers node/component/property operations only.
- Some editor features depend on engine state not fully transactional.
