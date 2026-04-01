#include "jetson_game_server/signaling/protocol.hpp"

#include <stdexcept>

namespace jgs::signaling {
namespace {

std::string requireString(const nlohmann::json& object, const char* key) {
  if (!object.contains(key) || !object.at(key).is_string()) {
    throw std::runtime_error(std::string("missing or invalid string field: ") + key);
  }
  return object.at(key).get<std::string>();
}

}  // namespace

nlohmann::json makeRegisterMessage(const std::string& jetson_id, const std::string& room_id) {
  return {
    {"type", "jetson.register"},
    {"jetson_id", jetson_id},
    {"room_id", room_id}
  };
}

nlohmann::json makeHeartbeatMessage(const std::string& jetson_id) {
  return {
    {"type", "jetson.heartbeat"},
    {"jetson_id", jetson_id}
  };
}

nlohmann::json makeSessionReadyMessage(const std::string& session_id, const std::string& player_id) {
  return {
    {"type", "session.ready"},
    {"session_id", session_id},
    {"player_id", player_id}
  };
}

nlohmann::json makeSessionClosedMessage(const std::string& session_id, const std::string& reason) {
  return {
    {"type", "session.closed"},
    {"session_id", session_id},
    {"reason", reason}
  };
}

nlohmann::json makeAnswerMessage(const std::string& session_id, const std::string& sdp) {
  return {
    {"type", "webrtc.answer"},
    {"session_id", session_id},
    {"sdp", sdp}
  };
}

nlohmann::json makeIceCandidateMessage(const IceCandidate& candidate) {
  return {
    {"type", "webrtc.ice_candidate"},
    {"session_id", candidate.session_id},
    {"candidate", candidate.candidate},
    {"mid", candidate.mid},
    {"mline_index", candidate.mline_index}
  };
}

nlohmann::json makeErrorMessage(const std::string& code, const std::string& message, const std::string& session_id) {
  nlohmann::json result = {
    {"type", "error"},
    {"code", code},
    {"message", message}
  };
  if (!session_id.empty()) {
    result["session_id"] = session_id;
  }
  return result;
}

IncomingMessage parseIncomingMessage(const nlohmann::json& message) {
  const auto type = requireString(message, "type");

  if (type == "session.create") {
    SessionCreate create;
    create.session_id = requireString(message, "session_id");
    create.viewer_id = requireString(message, "viewer_id");
    create.player_id = requireString(message, "player_id");
    IncomingMessage result{};
    result.type = IncomingType::kSessionCreate;
    result.session_create = create;
    return result;
  }

  if (type == "session.close") {
    SessionClose close;
    close.session_id = requireString(message, "session_id");
    close.reason = message.value("reason", "remote_close");
    IncomingMessage result{};
    result.type = IncomingType::kSessionClose;
    result.session_close = close;
    return result;
  }

  if (type == "webrtc.offer") {
    WebRtcOffer offer;
    offer.session_id = requireString(message, "session_id");
    offer.sdp = requireString(message, "sdp");
    IncomingMessage result{};
    result.type = IncomingType::kWebRtcOffer;
    result.offer = offer;
    return result;
  }

  if (type == "webrtc.ice_candidate") {
    IceCandidate candidate;
    candidate.session_id = requireString(message, "session_id");
    candidate.candidate = requireString(message, "candidate");
    candidate.mid = message.value("mid", "0");
    candidate.mline_index = message.value("mline_index", 0);
    IncomingMessage result{};
    result.type = IncomingType::kIceCandidate;
    result.ice_candidate = candidate;
    return result;
  }

  throw std::runtime_error("unsupported signaling message type: " + type);
}

}  // namespace jgs::signaling
