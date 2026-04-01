# Protocol

This document describes the MVP protocol implemented by the Jetson-side game server scaffold in this repository.

## Control Plane

Main server remains signaling/control plane only. Browser users signal through the main server, then the Jetson becomes the authoritative peer endpoint for media and browser input.

Session-scoped signaling messages use `session_id`.

## Jetson -> Main Server Messages

### `jetson.register`

```json
{
  "type": "jetson.register",
  "jetson_id": "jetson-demo-01",
  "room_id": "room-alpha"
}
```

### `jetson.heartbeat`

```json
{
  "type": "jetson.heartbeat",
  "jetson_id": "jetson-demo-01"
}
```

### `session.ready`

```json
{
  "type": "session.ready",
  "session_id": "demo-session-1",
  "player_id": "player_1"
}
```

### `webrtc.answer`

```json
{
  "type": "webrtc.answer",
  "session_id": "demo-session-1",
  "sdp": "v=0\ns=jetson-game-server-demo-answer:demo-session-1\n"
}
```

### `webrtc.ice_candidate`

```json
{
  "type": "webrtc.ice_candidate",
  "session_id": "demo-session-1",
  "candidate": "candidate:mock-udp-1 1 udp 2122260223 10.0.0.2 5000 typ host",
  "mid": "0",
  "mline_index": 0
}
```

### `session.closed`

```json
{
  "type": "session.closed",
  "session_id": "demo-session-1",
  "reason": "remote_close"
}
```

### `error`

```json
{
  "type": "error",
  "code": "unknown_session",
  "message": "cannot apply SDP offer to missing session",
  "session_id": "demo-session-1"
}
```

## Main Server -> Jetson Messages

### `session.create`

```json
{
  "type": "session.create",
  "session_id": "demo-session-1",
  "viewer_id": "viewer-1",
  "player_id": "player_1"
}
```

### `webrtc.offer`

```json
{
  "type": "webrtc.offer",
  "session_id": "demo-session-1",
  "sdp": "v=0\no=- 0 0 IN IP4 127.0.0.1\ns=demo-offer\n"
}
```

### `webrtc.ice_candidate`

```json
{
  "type": "webrtc.ice_candidate",
  "session_id": "demo-session-1",
  "candidate": "candidate:1 1 udp 2122260223 127.0.0.1 6000 typ host",
  "mid": "0",
  "mline_index": 0
}
```

### `session.close`

```json
{
  "type": "session.close",
  "session_id": "demo-session-1",
  "reason": "viewer_disconnected"
}
```

## Browser Data Channel

The Jetson peer owns the browser data channel. `InputMapper` parses and validates browser JSON before forwarding accepted actions into `GameMaster`.

### Browser -> Jetson

#### `ready`

```json
{ "type": "ready" }
```

#### `aim`

```json
{ "type": "aim", "yaw": 10.0, "pitch": 2.5 }
```

#### `fire`

```json
{ "type": "fire", "power": 0.82, "weapon": "basic" }
```

#### `end_turn`

```json
{ "type": "end_turn" }
```

#### `camera_select`

```json
{ "type": "camera_select", "source": "robot_2" }
```

#### `ping`

```json
{ "type": "ping", "ts": 123456 }
```

### Jetson -> Browser

#### `ack`

```json
{
  "type": "ack",
  "action": "fire",
  "player_id": "player_1",
  "power": 0.82,
  "weapon": "basic"
}
```

#### `error`

```json
{
  "type": "error",
  "code": "not_your_turn",
  "message": "only the active player can act"
}
```

#### `turn_state`

```json
{
  "type": "turn_state",
  "current_player_id": "player_1",
  "turn_timeout_ms": 30000
}
```

#### `hp_update`

```json
{
  "type": "hp_update",
  "target_player_id": "player_2",
  "attacker_player_id": "player_1",
  "damage": 35,
  "remaining_hp": 65,
  "alive": true
}
```

#### `match_state`

```json
{
  "type": "match_state",
  "match_id": "room-alpha",
  "phase": "in_progress",
  "turn_timeout_ms": 30000,
  "current_turn_player_id": "player_1",
  "players": [
    {
      "player_id": "player_1",
      "robot_id": "robot_1",
      "hp": 100,
      "alive": true,
      "ready": true
    }
  ]
}
```

#### `pong`

```json
{ "type": "pong", "ts": 123456 }
```

## ROS2 Contract

This repository ships a mock ROS2 bridge because `rclcpp` is not available in the current build environment. The intended MVP mapping is:

- command topic: `/gunbound/robot_commands`
- authoritative match state topic: `/gunbound/match_state`
- telemetry topic: `/gunbound/telemetry`
- referee hit topic: `/gunbound/referee_hit`

Expected QoS policy:

- reliable: robot commands, match-state updates, authoritative referee events
- best_effort: high-rate telemetry

Current command payload shape carried through the bridge seam:

```json
{
  "player_id": "player_1",
  "robot_id": "robot_1",
  "action": "fire",
  "payload": {
    "power": 0.82,
    "weapon": "basic"
  }
}
```

## Media Plane Contract

Robot video does not go over ROS2.

Current `MediaIngestManager` behavior:

- registers configured RTP/RTSP/test sources
- exposes `listSources`, `findSource`, and per-session selection
- tracks one selected source per viewer session

Intended real implementation:

- RTP/RTSP ingest through GStreamer
- source switching per viewer session
- WebRTC egress via `webrtcbin`
- pass-through or repacketization preferred over transcoding

## Error Handling

Validation errors are returned as structured `error` JSON. Current codes include:

- `invalid_request`
- `unknown_player`
- `not_your_turn`
- `match_not_running`
- `unknown_session`
- `unknown_source`
- `invalid_hit`

## Current MVP Scope

The current code fully implements:

- config loading
- signaling message parsing/serialization
- reconnect/heartbeat state
- per-session routing
- authoritative game rules
- browser input parsing and validation
- mock media selection
- mock referee hit flow
- mock browser demo client

The current code intentionally mocks:

- secure WebSocket networking
- real WebRTC peer negotiation/media forwarding
- real GStreamer ingest/egress
- real ROS2 publishers/subscribers
