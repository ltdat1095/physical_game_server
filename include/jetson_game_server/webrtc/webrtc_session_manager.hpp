#pragma once

#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "jetson_game_server/game/input_mapper.hpp"
#include "jetson_game_server/media/media_ingest_manager.hpp"
#include "jetson_game_server/signaling/protocol.hpp"

namespace jgs::webrtc {

struct ViewerSession {
  std::string session_id;
  std::string viewer_id;
  std::string player_id;
  std::string selected_source;
  std::string remote_offer_sdp;
  std::string local_answer_sdp;
  std::vector<signaling::IceCandidate> remote_candidates;
};

struct SessionManagerCallbacks {
  std::function<void(const std::string&, const std::string&)> on_answer_ready;
  std::function<void(const signaling::IceCandidate&)> on_local_ice_candidate;
  std::function<void(const std::string&, const std::string&)> on_outbound_data;
  std::function<void(const std::string&, const std::string&)> on_inbound_data;
  std::function<void(const std::string&, const std::string&, const std::string&)> on_error;
};

class WebRTCSessionManager {
public:
  explicit WebRTCSessionManager(media::MediaIngestManager& media_ingest_manager);

  void setCallbacks(SessionManagerCallbacks callbacks);
  void createSession(const std::string& session_id, const std::string& viewer_id, const std::string& player_id);
  void closeSession(const std::string& session_id);
  void handleOffer(const std::string& session_id, const std::string& sdp_offer);
  void handleRemoteIce(const signaling::IceCandidate& candidate);
  void receiveClientMessage(const std::string& session_id, const std::string& payload);
  bool selectSource(const std::string& session_id, const std::string& source_id);
  void sendServerMessage(const std::string& session_id, const nlohmann::json& message);

  std::optional<ViewerSession> session(const std::string& session_id) const;

private:
  media::MediaIngestManager& media_ingest_manager_;
  SessionManagerCallbacks callbacks_;
  std::unordered_map<std::string, ViewerSession> sessions_;
};

}  // namespace jgs::webrtc
