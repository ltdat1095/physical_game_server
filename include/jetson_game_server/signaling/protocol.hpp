#pragma once

#include <optional>
#include <string>

#include <nlohmann/json.hpp>

namespace jgs::signaling {

struct SessionCreate {
  std::string session_id;
  std::string viewer_id;
  std::string player_id;
};

struct SessionClose {
  std::string session_id;
  std::string reason;
};

struct WebRtcOffer {
  std::string session_id;
  std::string sdp;
};

struct IceCandidate {
  std::string session_id;
  std::string candidate;
  std::string mid;
  int mline_index{0};
};

enum class IncomingType {
  kSessionCreate,
  kSessionClose,
  kWebRtcOffer,
  kIceCandidate
};

struct IncomingMessage {
  IncomingType type;
  std::optional<SessionCreate> session_create;
  std::optional<SessionClose> session_close;
  std::optional<WebRtcOffer> offer;
  std::optional<IceCandidate> ice_candidate;
};

nlohmann::json makeRegisterMessage(const std::string& jetson_id, const std::string& room_id);
nlohmann::json makeHeartbeatMessage(const std::string& jetson_id);
nlohmann::json makeSessionReadyMessage(const std::string& session_id, const std::string& player_id);
nlohmann::json makeSessionClosedMessage(const std::string& session_id, const std::string& reason);
nlohmann::json makeAnswerMessage(const std::string& session_id, const std::string& sdp);
nlohmann::json makeIceCandidateMessage(const IceCandidate& candidate);
nlohmann::json makeErrorMessage(const std::string& code, const std::string& message, const std::string& session_id = "");

IncomingMessage parseIncomingMessage(const nlohmann::json& message);

}  // namespace jgs::signaling
