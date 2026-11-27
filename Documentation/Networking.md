# Networking

Built on ENet (`libs/enet`).

## Types

- `Client`, `Host` (in `Network/Connection.h`)
- `NetworkDictionary`, `NetworkIdDistributor`
- `Server`

## Component Integration

Components expose network identity (`NetworkId`) and callbacks: `onHostPeerConnect/Disconnect/Packet`, `onClientConnect/Disconnect/Packet/ConnectFail`.

## Usage Model

Starting and stopping a server or client is intentionally left to game modules loaded by the engine. The engine provides the networking primitives (`Client`, `Host`, `NetworkDictionary`) but does not itself call `Core::hostServer()` or `Core::connectToServer()`.

## Limitations

- No matchmaking, encryption, or reliability guarantees beyond ENet.
- Client/host callbacks are declared on `Component`; integration depends on the game module.
