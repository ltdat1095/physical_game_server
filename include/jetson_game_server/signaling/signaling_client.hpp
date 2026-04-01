#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "jetson_game_server/config/app_config.hpp"
#include "jetson_game_server/signaling/protocol.hpp"

namespace jgs::signaling {

class ISignalingTransport {
public:
  virtual ~ISignalingTransport() = default;
  virtual void connect(const std::string& url) = 0;
  virtual void disconnect() = 0;
  virtual bool isConnected() const = 0;
  virtual void send(const nlohmann::json& message) = 0;
};

class MockSignalingTransport final : public ISignalingTransport {
public:
  void connect(const std::string& url) override;
  void disconnect() override;
  bool isConnected() const override;
  void send(const nlohmann::json& message) override;

  void injectIncoming(const nlohmann::json& message);
  void setIncomingHandler(std::function<void(const nlohmann::json&)> handler);
  const std::vector<nlohmann::json>& sentMessages() const;

private:
  bool connected_{false};
  std::function<void(const nlohmann::json&)> incoming_handler_;
  std::vector<nlohmann::json> sent_messages_;
};

struct SignalingCallbacks {
  std::function<void(const SessionCreate&)> on_session_create;
  std::function<void(const SessionClose&)> on_session_close;
  std::function<void(const WebRtcOffer&)> on_offer;
  std::function<void(const IceCandidate&)> on_remote_ice;
  std::function<void(const std::string&)> on_error;
};

class SignalingClient {
public:
  SignalingClient(config::AppConfig config, std::shared_ptr<ISignalingTransport> transport);

  void setCallbacks(SignalingCallbacks callbacks);
  void start();
  void stop();
  void tick(std::chrono::steady_clock::time_point now);

  void sendSessionReady(const std::string& session_id, const std::string& player_id);
  void sendAnswer(const std::string& session_id, const std::string& sdp);
  void sendLocalIce(const IceCandidate& candidate);
  void sendSessionClosed(const std::string& session_id, const std::string& reason);
  void sendError(const std::string& code, const std::string& message, const std::string& session_id = "");

private:
  void connectIfNeeded(std::chrono::steady_clock::time_point now);
  void handleIncoming(const nlohmann::json& message);
  void sendRegister();

  config::AppConfig config_;
  std::shared_ptr<ISignalingTransport> transport_;
  SignalingCallbacks callbacks_;
  bool running_{false};
  bool registered_{false};
  std::chrono::steady_clock::time_point last_heartbeat_{};
  std::chrono::steady_clock::time_point next_reconnect_{};
  std::chrono::milliseconds reconnect_delay_{0};
};

}  // namespace jgs::signaling
