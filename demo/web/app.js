const sessionStateEl = document.getElementById("sessionState");
const transportStateEl = document.getElementById("transportState");
const stateListEl = document.getElementById("stateList");
const messageLogEl = document.getElementById("messageLog");
const cameraSelectEl = document.getElementById("cameraSelect");
const refreshCamerasButton = document.getElementById("refreshCameras");
const connectButton = document.getElementById("connectButton");
const videoEl = document.getElementById("video");

const mockCameras = [
  { id: "camera-front", label: "Front camera" },
  { id: "camera-left", label: "Left camera" },
  { id: "camera-right", label: "Right camera" }
];

const stateTimeline = [];
const messageTimeline = [];
let connected = false;

function formatPayload(payload) {
  return JSON.stringify(payload, null, 2);
}

function addLog(target, kind, title, payload) {
  const entry = document.createElement("article");
  entry.className = "log-entry";

  const kindEl = document.createElement("div");
  kindEl.className = "kind";
  kindEl.textContent = kind;

  const titleEl = document.createElement("div");
  titleEl.className = "title";
  titleEl.textContent = title;

  const bodyEl = document.createElement("div");
  bodyEl.className = "body";
  bodyEl.textContent = typeof payload === "string" ? payload : formatPayload(payload);

  entry.append(kindEl, titleEl, bodyEl);
  target.prepend(entry);
}

function renderState(state, detail) {
  sessionStateEl.textContent = state;
  stateTimeline.unshift({ state, detail });
  stateListEl.innerHTML = "";
  stateTimeline.slice(0, 8).forEach((item) => {
    addLog(stateListEl, "session_state", item.state, item.detail);
  });
}

function renderMessage(kind, title, payload) {
  messageTimeline.unshift({ kind, title, payload });
  messageLogEl.innerHTML = "";
  messageTimeline.slice(0, 12).forEach((item) => {
    addLog(messageLogEl, item.kind, item.title, item.payload);
  });
}

function setTransport(text) {
  transportStateEl.textContent = text;
}

async function loadCameras() {
  cameraSelectEl.innerHTML = "";

  let devices = mockCameras;
  if (navigator.mediaDevices?.enumerateDevices) {
    try {
      const allDevices = await navigator.mediaDevices.enumerateDevices();
      const videoInputs = allDevices.filter((device) => device.kind === "videoinput");
      if (videoInputs.length > 0) {
        devices = videoInputs.map((device, index) => ({
          id: device.deviceId || `camera-${index}`,
          label: device.label || `Camera ${index + 1}`
        }));
      }
    } catch {
      devices = mockCameras;
    }
  }

  devices.forEach((camera) => {
    const option = document.createElement("option");
    option.value = camera.id;
    option.textContent = camera.label;
    cameraSelectEl.append(option);
  });

  if (devices.length === 0) {
    const option = document.createElement("option");
    option.value = "";
    option.textContent = "No cameras available";
    cameraSelectEl.append(option);
  }
}

function simulateSessionJoin() {
  if (connected) {
    return;
  }

  connected = true;
  connectButton.textContent = "Connected";
  connectButton.disabled = true;
  setTransport("mock transport connected");
  renderState("connecting", { transport: "mock websocket", role: "player" });
  renderMessage("signaling", "client -> main server", {
    type: "join",
    sessionId: "demo-session",
    playerId: "player-1"
  });

  window.setTimeout(() => {
    renderState("ready", { peer: "jetson-peer", rtc: "pending" });
    renderMessage("signaling", "main server -> client", {
      type: "session_state",
      state: "ready"
    });
  }, 500);

  window.setTimeout(() => {
    renderState("in_game", { turn: 1, activePlayer: "player-1" });
    renderMessage("data_channel", "jetson-peer -> browser", {
      type: "game_state",
      turn: 1,
      activePlayer: "player-1"
    });
  }, 1000);
}

function sendControl(action) {
  const payloadMap = {
    "move-left": { type: "control", action: "move", direction: "left" },
    "move-right": { type: "control", action: "move", direction: "right" },
    fire: { type: "control", action: "fire", power: 72 },
    boost: { type: "control", action: "boost" },
    "end-turn": { type: "control", action: "end_turn" },
    ping: { type: "control", action: "ping", ts: Date.now() }
  };

  const payload = payloadMap[action];
  if (!payload) {
    return;
  }

  renderMessage("data_channel", `browser -> jetson-peer (${action})`, payload);
  renderState("in_game", { lastAction: action });
}

async function attachMockVideo(cameraId) {
  if (!navigator.mediaDevices?.getUserMedia) {
    return;
  }

  try {
    const stream = await navigator.mediaDevices.getUserMedia({
      video: cameraId ? { deviceId: { exact: cameraId } } : true,
      audio: false
    });
    videoEl.srcObject = stream;
    setTransport(`camera stream attached: ${cameraSelectEl.selectedOptions[0]?.textContent || cameraId}`);
  } catch (error) {
    renderMessage("system", "camera unavailable", {
      message: error instanceof Error ? error.message : "getUserMedia failed"
    });
  }
}

cameraSelectEl.addEventListener("change", () => {
  const selectedLabel = cameraSelectEl.selectedOptions[0]?.textContent || "camera";
  renderMessage("system", "camera selected", {
    cameraId: cameraSelectEl.value,
    label: selectedLabel
  });
  attachMockVideo(cameraSelectEl.value);
});

refreshCamerasButton.addEventListener("click", async () => {
  await loadCameras();
  renderMessage("system", "camera list refreshed", {
    count: cameraSelectEl.options.length
  });
});

connectButton.addEventListener("click", simulateSessionJoin);

document.querySelectorAll("[data-action]").forEach((button) => {
  button.addEventListener("click", () => sendControl(button.dataset.action));
});

async function init() {
  renderState("idle", { note: "waiting for connection" });
  renderMessage("system", "demo initialized", {
    mode: "mock signaling",
    endpoint: "/mock/ws"
  });

  await loadCameras();
  if (cameraSelectEl.value) {
    await attachMockVideo(cameraSelectEl.value);
  }
}

void init();
