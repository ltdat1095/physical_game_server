#include "jetson_game_server/webrtc/webrtc_session_manager.hpp"

namespace jgs::webrtc {

WebRTCSessionManager::WebRTCSessionManager(media::MediaIngestManager& media_ingest_manager)
    : media_ingest_manager_(media_ingest_manager) {}

void WebRTCSessionManager::setCallbacks(SessionManagerCallbacks callbacks) {
  callbacks_ = std::move(callbacks);
}

void WebRTCSessionManager::createSession(const std::string& session_id, const std::string& viewer_id, const std::string& player_id) {
  auto session = ViewerSession{
    .session_id = session_id,
    .viewer_id = viewer_id,
    .player_id = player_id,
    .selected_source = "",
    .remote_offer_sdp = "",
    .local_answer_sdp = "",
    .remote_candidates = {}
  };

  const auto sources = media_ingest_manager_.listSources();
  if (!sources.empty()) {
    session.selected_source = sources.front().source_id;
    media_ingest_manager_.assignSourceToSession(session_id, session.selected_source);
  }

  sessions_[session_id] = std::move(session);
}

void WebRTCSessionManager::closeSession(const std::string& session_id) {
  sessions_.erase(session_id);
}

void WebRTCSessionManager::handleOffer(const std::string& session_id, const std::string& sdp_offer) {
  auto it = sessions_.find(session_id);
  if (it == sessions_.end()) {
    if (callbacks_.on_error) {
      callbacks_.on_error(session_id, "unknown_session", "cannot apply SDP offer to missing session");
    }
    return;
  }

  auto& session = it->second;
  session.remote_offer_sdp = sdp_offer;
  session.local_answer_sdp = "v=0\ns=jetson-game-server-demo-answer:" + session_id + "\n";

  if (callbacks_.on_answer_ready) {
    callbacks_.on_answer_ready(session_id, session.local_answer_sdp);
  }

  if (callbacks_.on_local_ice_candidate) {
    callbacks_.on_local_ice_candidate({
      .session_id = session_id,
      .candidate = "candidate:mock-udp-1 1 udp 2122260223 10.0.0.2 5000 typ host",
      .mid = "0",
      .mline_index = 0
    });
  }
}

void WebRTCSessionManager::handleRemoteIce(const signaling::IceCandidate& candidate) {
  auto it = sessions_.find(candidate.session_id);
  if (it == sessions_.end()) {
    if (callbacks_.on_error) {
      callbacks_.on_error(candidate.session_id, "unknown_session", "cannot apply ICE to missing session");
    }
    return;
  }
  it->second.remote_candidates.push_back(candidate);
}

void WebRTCSessionManager::receiveClientMessage(const std::string& session_id, const std::string& payload) {
  if (!sessions_.contains(session_id)) {
    if (callbacks_.on_error) {
      callbacks_.on_error(session_id, "unknown_session", "cannot route data channel payload for missing session");
    }
    return;
  }
  if (callbacks_.on_inbound_data) {
    callbacks_.on_inbound_data(session_id, payload);
  }
}

bool WebRTCSessionManager::selectSource(const std::string& session_id, const std::string& source_id) {
  auto it = sessions_.find(session_id);
  if (it == sessions_.end()) {
    return false;
  }
  if (!media_ingest_manager_.assignSourceToSession(session_id, source_id)) {
    return false;
  }
  it->second.selected_source = source_id;
  return true;
}

void WebRTCSessionManager::sendServerMessage(const std::string& session_id, const nlohmann::json& message) {
  if (callbacks_.on_outbound_data) {
    callbacks_.on_outbound_data(session_id, message.dump());
  }
}

std::optional<ViewerSession> WebRTCSessionManager::session(const std::string& session_id) const {
  const auto it = sessions_.find(session_id);
  if (it == sessions_.end()) {
    return std::nullopt;
  }
  return it->second;
}

}  // namespace jgs::webrtc
