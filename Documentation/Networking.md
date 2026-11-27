# Networking

Built on ENet (`libs/enet`).

## Types

- `Client`, `Host` (in `Network/Connection.h`)
- `NetworkDictionary`, `NetworkIdDistributor`
- `Server`

## Component Integration

Components expose network identity (`NetworkId`) and callbacks: `onHostPeerConnect/Disconnect/Packet`, `onClientConnect/Disconnect/Packet/ConnectFail`.

## Limitations

- `Core::hostServer()` and `Core::connectToServer()` are commented out in `Core.h`; networking is not fully wired into the editor/runtime.
- No matchmaking, encryption, or reliability guarantees beyond ENet.
