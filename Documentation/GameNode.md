# GameNode

`TealEngine` uses a hierarchical `GameNode` tree. Nodes own child nodes and
`Component` instances, while components implement behavior and rendering,
physics, input, editor, and networking callbacks.

## Core Classes

| Class | Purpose |
|---|---|
| `GameNode` | Base hierarchy node: children, tags, components, activity, serialization, and destruction. |
| `GameNode3D` | 3D node with a relative `Transform` and world-transform calculation. |
| `GameNodeGUI` | GUI hierarchy node with layout units, bounds, scrolling, and redraw handling. |
| `SceneNode` | Scene root that distributes scene-wide callbacks and maintains component callback lists. |
| `Component` | Behavior base class attached to a `GameNode`. |
| `ComponentFactory` | Component registration and construction by serialized class name. |
| `IProp` | Interface for serialized and ImGui-editable component properties. |
| `GameNodeProp` | Component property that stores a reference to a `GameNode`. |
| `Transform` | Matrix-backed position, scale, and rotation transform. |

## Hierarchy

Every node may have one parent and multiple children. Use the hierarchy API
for ownership and lookups:

- `addChild()` attaches a child to a node.
- `removeChild()` detaches a child.
- `getParent()` and `getChildren()` access direct hierarchy relationships.
- `findChildrenByType<T>()` searches direct children; set `includeDescendants` to
  search descendants.
- `findComponentsByType<T>()` searches attached components; set `recursive`
  to include descendants.
- `getParentOfType<T>()` walks the node's direct parent pointer for the first
  matching derived type.

The older names `addChilds`, `getChilds`, `getAllChilds`, `findChildsByName`,
`findChildsByType`, `dettachComponent`, and `updateChildrenHierarcyDepths`
remain available as compatibility aliases. New code should use the correctly
spelled `addChildren`, `getChildren`, `getAllChildren`, `findChildrenByName`,
`findChildrenByType`, `detachComponent`, and
`updateChildrenHierarchyDepths` names.

The node's effective activity is the result of its own active state and all
ancestor active states. Use `getActiveThis()` for this node's local state and
`getActive()` for its effective state.

## Components

Create components by deriving from `Component`, implement the callbacks needed
for the component's behavior, and register the component with
`ComponentFactory` so it can be constructed during deserialization.

The `EXPORT_COMPONENT(ComponentType)` macro registers a component class by
its C++ type name and exports a factory registration object.

Attach components through `GameNode::attachComponent()`. Attaching a component
that belongs to another node first detaches it from that node.

Relevant lifecycle callbacks include:

- `onAttach()` after attachment
- `update()` every active frame
- `editorUpdate()` every active editor frame
- `onAwake()` when a component becomes active
- `onSleep()` when a component becomes inactive
- `onDestroy()` before destruction

The complete callback set is declared on `Component`; implementations can
override only the callbacks their component uses.

## Scene Events

`SceneNode` maintains scene-wide callback lists for components in its
hierarchy. Components receive scene callbacks only after their owning node is
associated with the scene root.

Scene callbacks include hierarchy changes, window resizing, input, and
networking events. Keep scene-level work in `SceneNode` or its registered
callback lists rather than duplicating hierarchy scans in individual
components.

## Serialization

Nodes and components provide `toJson()`/factory-based deserialization APIs.
Serialized node and component IDs should be treated as runtime identity data;
do not manually reuse or remap IDs without the corresponding hierarchy or
component updates.

The property system is used for serializable component fields:

1. Create an `IProp` or `TProp<T>` implementation.
2. Add it with `Component::addProp()`.
3. Implement `get()`, `set()`, and `display()` for custom property types.

Properties are owned by the component and released with it.

## Destruction

Call `GameNode::destroy()` to mark a node for deferred deletion. Call
`GameNode::cleanupDestroyed()` after frame updates to remove all queued
nodes and release their components.

Use `isValidNode()` before retaining or dereferencing a node pointer after
destruction or hierarchy cleanup.
