#include "jetson_game_server/signaling/signaling_client.hpp"

#include <algorithm>
#include <utility>

#include "jetson_game_server/common/logger.hpp"

namespace jgs::signaling {

void MockSignalingTransport::connect(const std::string&) {
  connected_ = true;
}

void MockSignalingTransport::disconnect() {
  connected_ = false;
}

bool MockSignalingTransport::isConnected() const {
  return connected_;
}

void MockSignalingTransport::send(const nlohmann::json& message) {
  sent_messages_.push_back(message);
}

void MockSignalingTransport::injectIncoming(const nlohmann::json& message) {
  if (incoming_handler_) {
    incoming_handler_(message);
  }
}

void MockSignalingTransport::setIncomingHandler(std::function<void(const nlohmann::json&)> handler) {
  incoming_handler_ = std::move(handler);
}

const std::vector<nlohmann::json>& MockSignalingTransport::sentMessages() const {
  return sent_messages_;
}

SignalingClient::SignalingClient(config::AppConfig config, std::shared_ptr<ISignalingTransport> transport)
    : config_(std::move(config)), transport_(std::move(transport)) {
  if (const auto mock = std::dynamic_pointer_cast<MockSignalingTransport>(transport_)) {
    mock->setIncomingHandler([this](const nlohmann::json& message) { handleIncoming(message); });
  }
}

void SignalingClient::setCallbacks(SignalingCallbacks callbacks) {
  callbacks_ = std::move(callbacks);
}

void SignalingClient::start() {
  running_ = true;
  registered_ = false;
  reconnect_delay_ = std::chrono::milliseconds(config_.reconnect_initial_ms);
  next_reconnect_ = std::chrono::steady_clock::now();
}

void SignalingClient::stop() {
  running_ = false;
  transport_->disconnect();
}

void SignalingClient::tick(const std::chrono::steady_clock::time_point now) {
  if (!running_) {
    return;
  }

  connectIfNeeded(now);

  if (!transport_->isConnected()) {
    return;
  }

  if (!registered_) {
    sendRegister();
    registered_ = true;
    last_heartbeat_ = now;
    return;
  }

  if (now - last_heartbeat_ >= std::chrono::milliseconds(config_.heartbeat_interval_ms)) {
    transport_->send(makeHeartbeatMessage(config_.jetson_id));
    last_heartbeat_ = now;
  }
}

void SignalingClient::sendSessionReady(const std::string& session_id, const std::string& player_id) {
  transport_->send(makeSessionReadyMessage(session_id, player_id));
}

void SignalingClient::sendAnswer(const std::string& session_id, const std::string& sdp) {
  transport_->send(makeAnswerMessage(session_id, sdp));
}

void SignalingClient::sendLocalIce(const IceCandidate& candidate) {
  transport_->send(makeIceCandidateMessage(candidate));
}

void SignalingClient::sendSessionClosed(const std::string& session_id, const std::string& reason) {
  transport_->send(makeSessionClosedMessage(session_id, reason));
}

void SignalingClient::sendError(const std::string& code, const std::string& message, const std::string& session_id) {
  transport_->send(makeErrorMessage(code, message, session_id));
}

void SignalingClient::connectIfNeeded(const std::chrono::steady_clock::time_point now) {
  if (transport_->isConnected() || now < next_reconnect_) {
    return;
  }

  common::Logger::log(common::LogLevel::kInfo, "signaling", "connecting transport");
  transport_->connect(config_.signal_url);

  if (!transport_->isConnected()) {
    reconnect_delay_ = std::min(reconnect_delay_ * 2, std::chrono::milliseconds(config_.reconnect_max_ms));
    next_reconnect_ = now + reconnect_delay_;
    return;
  }

  reconnect_delay_ = std::chrono::milliseconds(config_.reconnect_initial_ms);
  registered_ = false;
}

void SignalingClient::handleIncoming(const nlohmann::json& message) {
  try {
    const auto parsed = parseIncomingMessage(message);

    switch (parsed.type) {
      case IncomingType::kSessionCreate:
        if (callbacks_.on_session_create) {
          callbacks_.on_session_create(*parsed.session_create);
        }
        break;
      case IncomingType::kSessionClose:
        if (callbacks_.on_session_close) {
          callbacks_.on_session_close(*parsed.session_close);
        }
        break;
      case IncomingType::kWebRtcOffer:
        if (callbacks_.on_offer) {
          callbacks_.on_offer(*parsed.offer);
        }
        break;
      case IncomingType::kIceCandidate:
        if (callbacks_.on_remote_ice) {
          callbacks_.on_remote_ice(*parsed.ice_candidate);
        }
        break;
    }
  } catch (const std::exception& ex) {
    if (callbacks_.on_error) {
      callbacks_.on_error(ex.what());
    }
  }
}

void SignalingClient::sendRegister() {
  transport_->send(makeRegisterMessage(config_.jetson_id, config_.room_id));
}

}  // namespace jgs::signaling
