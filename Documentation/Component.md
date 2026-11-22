
# Component

## Overview

`TealEngine::Component` is the base class for all components in TealEngine.

Components provide modular functionality that can be attached to `GameNode` instances. They are the primary mechanism for extending nodes with behavior, rendering functionality, networking capabilities, input handling, and custom data.

A component can:

- Execute logic every frame.
- Receive lifecycle notifications.
- Access its parent `GameNode`.
- React to hierarchy and scene changes.
- Participate in rendering and post-processing.
- Receive mouse and keyboard events.
- Handle collision events.
- Communicate through the networking system.
- Expose editable and serializable properties.
- Participate in the engine editor.

Most components should inherit from `Component` and override only the callbacks they need.

---

## 1. Basic Usage

### Creating a component

To create a custom component, inherit from `Component`:

```cpp
class MovementComponent : public Component
{
public:
    void update() override
    {
        // Movement logic.
    }

    void onAttach() override
    {
        // Initialization after attachment.
    }
};
```

### Attaching a component

Components are attached to `GameNode` instances through the node's component management interface.

```cpp
GameNode* node = new GameNode();

node->attachComponent(new MovementComponent());
```

The node becomes the component's parent.

### Accessing the parent

A component can access its parent node using:

```cpp
GameNode* parent = getParent();
```

It can also retrieve its parent as a specific derived type:

```cpp
SceneNode* sceneNode = getParentOfType<SceneNode>();
```

The templated getter uses `dynamic_cast`. It returns `nullptr` if the parent is not of the requested type.

---

## 2. Component Lifecycle

Components have a lifecycle managed by the engine.

### Construction

The constructor initializes the component's internal state and registers it in the global component registry.

Each component receives a unique runtime ID under normal engine-managed construction.

### Attachment

When a component is attached to a node, its parent reference is updated.

The engine tracks whether the component's `onAttach()` callback has been called.

### Update

While active, components receive their update callbacks according to the engine's update pipeline.

### Deactivation and activation

Components can receive `onSleep()` and `onAwake()` notifications when their active state changes.

### Destruction

When a component is destroyed:

- It is removed from the global component registry.
- Its ID registration is removed.
- It is detached from its parent if necessary.
- Its registered properties are destroyed.
- Keyboard character-input focus is released if the component owns it.

The exact ordering of lifecycle callbacks is controlled by the engine.

### Lifecycle callback reference

| Callback | Purpose |
|---|---|
| `onAttach()` | Called when the component is attached. |
| `onParentChange()` | Notifies the component of a parent hierarchy change. |
| `update()` | Per-frame runtime update. |
| `editorUpdate()` | Per-frame editor-mode update. |
| `onAwake()` | Called when the component becomes active. |
| `onSleep()` | Called when the component becomes inactive. |
| `onDestroy()` | Destruction notification. |

These callbacks have empty default implementations and can be overridden independently.

---

## 3. Component State

### Active state

Components expose an active flag:

```cpp
component->setActive(false);
```

Retrieve the component's active flag:

```cpp
bool active = component->getActive();
```

`isActive()` checks both the component's active state and its parent's active state.

A component without a parent is considered inactive by `isActive()`.

The component's active flag and its effective active state are therefore not necessarily equivalent.

### Name

Components have a name that can be changed at runtime:

```cpp
component->rename("Movement");
```

Retrieve the name:

```cpp
const std::string& name = component->getName();
```

The name is primarily intended for identification in the editor.

### ID

Each component has a runtime integer ID.

```cpp
int id = component->getId();
```

IDs can be changed using:

```cpp
component->setId(100);
```

The static lookup function retrieves a registered component:

```cpp
Component* component = Component::getComponentById(100);
```

It returns `nullptr` when no component with that ID exists.

### Validity checking

Use `isValidComponent()` to check whether a pointer currently refers to an object registered as a component:

```cpp
if (Component::isValidComponent(component))
{
    // Component is registered.
}
```

This is a registry membership check, not a general-purpose memory-safety guarantee. It does not make dereferencing an arbitrary dangling pointer safe.

---

## 4. Rendering

Components can participate in multiple rendering stages.

All rendering callbacks receive rendering state, frustum information, and the available render texture collection where applicable.

### Rendering callbacks

| Callback | Purpose |
|---|---|
| `render()` | Main component rendering stage. |
| `shadowRender()` | Shadow rendering stage. |
| `postRender()` | Rendering after the main rendering stage. |
| `transparentRender()` | Transparent geometry rendering stage. |
| `GUIRender()` | Draws GUI elements after the 3D renderer. |
| `postProcess()` | Allows component-specific post-processing. |
| `imGuiRender()` | Renders component-specific ImGui interfaces. |

### FrustumPlanes

`FrustumPlanes` contains the six planes defining a viewing frustum.

Each plane consists of:

- A normal vector.
- A distance value.

The planes are:

- Near
- Far
- Left
- Right
- Up
- Bottom

Components can use this information for visibility checks and rendering decisions.

### RenderTexturesCollection

`RenderTexturesCollection` provides access to the engine's rendering texture identifiers.

Available textures include:

- Color
- Position
- Normal
- Specular
- Unlit
- Depth
- Transparent position alpha
- Transparent normal

These values are texture identifiers managed by the renderer.

---

## 5. Input Events

Components can receive input callbacks from the engine.

### Mouse events

| Callback | Description |
|---|---|
| `onClick()` | Called when a mouse button is pressed and released while hovering over the associated node. |
| `onWindowMousePress()` | Mouse button pressed at window level. |
| `onWindowMouseRelease()` | Mouse button released at window level. |
| `onMousePress()` | Mouse button pressed. |
| `onMouseRelease()` | Mouse button released. |

### Keyboard events

| Callback | Description |
|---|---|
| `onKeyPress()` | Keyboard key pressed. |
| `onKeyRepeat()` | Keyboard key repeated. |
| `onKeyRelease()` | Keyboard key released. |
| `onChar()` | Character input received. |

The engine determines which components receive these events.

---

## 6. Hierarchy and Scene Events

Components can observe changes to their parent node's hierarchy.

### Local hierarchy events

| Callback | Description |
|---|---|
| `onChildAdd()` | A child node was added. |
| `onChildRemove()` | A child node was removed. |
| `onComponentAdd()` | A component was added. |
| `onComponentRemove()` | A component was removed. |

These callbacks provide the affected object and its parent node.

### Scene hierarchy events

Scene-level callbacks notify components about hierarchy changes occurring within their scene.

| Callback | Description |
|---|---|
| `onSceneChildAdd()` | A node was added to the scene. |
| `onSceneChildRemove()` | A node was removed from the scene. |
| `onSceneComponentAdd()` | A component was added to the scene. |
| `onSceneComponentRemove()` | A component was removed from the scene. |

These callbacks are useful for systems that need to track scene-wide objects rather than only direct children.

---

## 7. Collision Events

Components can receive collision notifications:

```cpp
void onCollision(const Collision& collision) override
{
    // Handle collision.
}
```

The `Collision` object contains information about the collision detected by the physics or collision system.

The component does not independently perform collision detection through this callback.

---

## 8. Networking

Components support network-related callbacks and network identity management.

### Network identity

Each component has a `NetworkId`.

```cpp
component->setNetworkId(networkId);
```

Retrieve the current network ID:

```cpp
NetworkId id = component->getNetworkId();
```

When a component belongs to a scene node, changing its network ID also informs the scene so that its network registration can be updated.

### Host callbacks

| Callback | Description |
|---|---|
| `onHostPeerConnect()` | A client connected to the host. |
| `onHostPeerDisconnect()` | A client disconnected from the host. |
| `onHostPeerPacket()` | A packet was received from a client. |

### Client callbacks

| Callback | Description |
|---|---|
| `onClientConnect()` | The client connected to a host. |
| `onClientDisconnect()` | The client disconnected from a host. |
| `onClientPacket()` | A packet was received from the host. |
| `onClientConnectFail()` | A connection attempt failed. |

### Example

```cpp
class NetworkComponent : public Component
{
public:
    void onClientPacket(
        const void* data,
        int size
    ) override
    {
        // Process received packet.
    }

    void onHostPeerConnect(PeerInfo& peerInfo) override
    {
        // Handle new peer.
    }
};
```

The actual network transport and packet delivery are managed by the engine's networking system.

---

## 9. Serializable Properties

Components can expose properties that are editable through the engine editor and included in component serialization.

Properties are represented by objects implementing `IProp`.

### Registering a property

Properties can be registered using:

```cpp
addProp(property, "Property Name");
```

The component owns registered property objects and destroys them when they are removed or when the component is destroyed.

### Removing a property

```cpp
removeProp("Property Name");
```

### Updating properties

The following methods are available:

| Method | Description |
|---|---|
| `setProp()` | Deserializes and applies a property value. |
| `storeProp()` | Stores a serialized value without applying the normal property-setting callback. |
| `refreshProps()` | Refreshes registered properties. |
| `onPropSet()` | Called after a property is changed through `setProp()` or the editor. |
| `onPropRefresh()` | Called after all properties have been refreshed. |

### Example

```cpp
class HealthComponent : public Component
{
public:
    HealthComponent()
    {
        addProp(
            new FloatProp(&health),
            "Health"
        );
    }

    float health = 100.0f;

    void onPropSet(const std::string& propName) override
    {
        if (propName == "Health")
        {
            // React to health changes.
        }
    }
};
```

The example assumes a compatible `FloatProp` implementation exists in the property system.

### Editor integration

`displayProps()` displays registered properties using ImGui.

It also provides:

- Component name display.
- Drag-and-drop component handling.
- Network ID selection for network-aware components.
- Component deletion controls.
- Property editing.

The `componentDeleted` argument is set when the user selects the delete option. Actual component destruction is handled by the editor.

---

## 10. Serialization

Components can be serialized to JSON and reconstructed through the component factory.

### Serialization

```cpp
Json json = component->toJson();
```

The serialized representation contains:

| Field | Description |
|---|---|
| `class` | Component factory class identifier. |
| `netid` | Optional network ID label index. |
| `props` | Array of serialized properties. |

A property entry contains:

```json
{
    "name": "Health",
    "value": 100.0
}
```

### Deserialization

```cpp
Component* component = Component::fromJson(json);
```

The component factory is responsible for constructing the appropriate component type.

After construction, the component's network ID and serialized properties are restored.

If the class cannot be instantiated, deserialization returns `nullptr`.

**Important:** The class identifier used during serialization must match the identifier registered in `ComponentFactory`. The editor-visible component name should not be used as a factory identifier unless they are intentionally the same.

---

## 11. Attach Callback State

The component tracks whether its `onAttach()` callback has been called.

### Checking callback state

```cpp
bool called =
    component->isOnAttachCallbackHasBeenCalled();
```

### Cancelling the next callback

```cpp
component->cancelOnAttachCallback();
```

This marks the callback as already called, preventing the engine's next pending attachment callback from being executed.

The engine controls when the callback state is reset.

---

## 12. Static Members

### Component::base

`Component::base` is a special base component instance.

It is used by the engine's virtual method inspection system to determine whether a derived component overrides specific callbacks.

For example:

```cpp
isMethodOverriden(
    Component::base,
    component,
    &Component::onClientPacket
);
```

This is used by the editor to determine whether a component implements networking functionality.

### Global registries

The class maintains two static registries:

- `idMap`: Maps component IDs to component instances.
- `allComponents`: Tracks currently registered component instances.

These registries are used for component lookup and validity checks.

They are internal implementation details and should not be modified directly.

---

## 13. Best Practices

When implementing custom components:

1. Override only the callbacks your component actually needs.
2. Use `onAttach()` for initialization that requires an assigned parent.
3. Avoid assuming that `getParent()` always returns a valid pointer.
4. Use `isActive()` when checking whether a component should participate in runtime logic.
5. Register editable data through the property system.
6. Use `onPropSet()` to react to editor or serialized property changes.
7. Keep rendering logic in the appropriate rendering callback.
8. Avoid manually deleting properties after transferring ownership to `addProp()`.
9. Do not retain component pointers beyond their lifetime.
10. Keep network packet handling independent of rendering and editor code.

---

## 14. Design Responsibilities

The `Component` class acts as the integration point between several engine subsystems:

| Subsystem | Component responsibility |
|---|---|
| GameNode | Parent-child integration and lifecycle. |
| Renderer | Rendering callbacks and render resources. |
| Physics | Collision notifications. |
| Input | Mouse and keyboard events. |
| Scene | Scene-wide hierarchy notifications. |
| Networking | Network identity and packet callbacks. |
| Properties | Serializable and editable component data. |
| Editor | ImGui inspection and component editing. |
| ComponentFactory | Component construction and deserialization. |

The class is designed as an extensible base rather than a complete implementation of any individual subsystem.

Custom components should focus on their own behavior and use the provided callbacks to interact with the engine.
