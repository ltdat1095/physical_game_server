# Jetson Game Server

Jetson-side authoritative game server MVP for a turn-based physical Gunbound-like game.

This repository was scaffolded from scratch because the original repo was effectively empty. The code is organized around the required control-plane and media-plane split, with buildable mock seams where ROS2, GStreamer, and a real WebRTC stack are not available in the current environment.

## Architecture

- `SignalingClient`: persistent Jetson-to-main-server signaling client with session-scoped routing, heartbeat, and reconnect/backoff state.
- `WebRTCSessionManager`: owns one viewer session per browser, tracks selected media source, mock SDP answer generation, mock ICE exchange, and data-channel ingress/egress hooks.
- `MediaIngestManager`: tracks available robot/local video sources and binds one selected source per viewer session.
- `ROS2Bridge`: mock ROS2 publisher bridge for robot commands and authoritative match-state publication, with a clean seam for a future `rclcpp` implementation.
- `GameMaster`: authoritative 4-player turn-based state machine enforcing turn ownership, HP, alive/dead state, ready flow, timeout metadata, and match lifecycle.
- `RefereeEventBridge`: mock local referee/AI hit-event input that feeds authoritative damage updates into `GameMaster`.
- `InputMapper`: JSON parser/validator for browser data-channel messages.

## Repository Layout

- `CMakeLists.txt`: standalone CMake build.
- `package.xml`: minimal package manifest for colcon-oriented environments.
- `config/game_server.yaml`: runtime config for signaling, ICE, streams, and ROS2 topics.
- `include/jetson_game_server`: public headers.
- `src/`: implementation.
- `tests/`: state-machine and protocol parsing tests.
- `demo/web/`: static browser demo client.
- `docs/protocol.md`: signaling, data-channel, ROS2, and media protocol notes.

## Build

Local build in this environment:

```bash
cmake -S . -B build
cmake --build build -j4
ctest --test-dir build --output-on-failure
```

Run the local demo executable:

```bash
./build/jetson_game_server config/game_server.yaml
```

That demo path uses:

- mock signaling transport
- mock WebRTC session manager behavior
- mock ROS2 bridge
- configurable media source registry
- real YAML config loading
- real JSON protocol parsing
- real authoritative game-state transitions

## Demo Mode

`demo_mode: true` in [`config/game_server.yaml`](/home/ltdat/Desktop/physical_gunbound/game_server/config/game_server.yaml) runs a local scripted flow:

1. Jetson registers and heartbeats over the mock signaling transport.
2. Four viewer/player sessions are created.
3. Mock SDP offer/answer and ICE exchange occur per session.
4. Each player sends `ready` over the mock data channel.
5. `GameMaster` starts the match and assigns the first turn.
6. Player 1 sends `aim`, `fire`, `camera_select`, and `end_turn`.
7. A mock referee hit event reduces Player 2 HP.
8. Player 2 sends `ping` and receives `pong`.

The browser demo client is static and can be opened directly:

```bash
xdg-open demo/web/index.html
```

Or serve it locally:

```bash
python3 -m http.server 8080 -d demo/web
```

The browser client currently visualizes a placeholder video surface and mock session/data-channel flow. It is intended as the handoff UI seam for a real browser WebRTC peer.

## Jetson / ROS2 Integration Notes

For a real Jetson deployment:

- Source the Jetson SDK environment before building, for example `/opt/jetson-perception-sdk/environment-setup-armv8a-poky-linux`.
- Replace `MockROS2Bridge` with a `rclcpp`-backed implementation using:
  - reliable QoS for commands and authoritative game events
  - best-effort QoS for telemetry
- Replace the mock signaling transport with a secure WebSocket client implementation.
- Replace the mock `WebRTCSessionManager` answer generation with a real `webrtcbin` session.
- Replace `MediaIngestManager`'s registry-only behavior with actual GStreamer RTP/RTSP ingest and source switching.

The code was structured to make those replacements local rather than forcing a rewrite of the game logic.

## Assumptions

- The environment used for this task does not provide ROS2 Humble headers or GStreamer development packages.
- The MVP therefore uses mocks for transport/media/ROS2 integration but preserves the module boundaries required for Jetson deployment.
- Player-to-robot mapping is fixed `player_1 -> robot_1` through `player_4 -> robot_4` in the current demo.
- Match commands are modeled as JSON payloads sent through the ROS2 bridge seam to avoid inventing full ROS2 interface packages without the actual middleware present.

## Extension Points

- Add a real `SecureWebSocketTransport` behind `ISignalingTransport`.
- Add a `GStreamerMediaPipeline` behind `MediaIngestManager`.
- Add a `GStreamerWebRTCSessionManager` or `webrtcbin`-backed peer implementation behind the existing session manager contract.
- Add an `rclcpp` bridge implementation behind `IROS2Bridge`.
- Replace the scripted demo sequence in [`src/main.cpp`](/home/ltdat/Desktop/physical_gunbound/game_server/src/main.cpp) with a long-lived runtime service loop and external event sources.
