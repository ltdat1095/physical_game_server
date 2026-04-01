#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>

#include "jetson_game_server/common/logger.hpp"
#include "jetson_game_server/config/app_config.hpp"
#include "jetson_game_server/game/game_master.hpp"
#include "jetson_game_server/game/input_mapper.hpp"
#include "jetson_game_server/media/media_ingest_manager.hpp"
#include "jetson_game_server/referee/referee_event_bridge.hpp"
#include "jetson_game_server/ros2/ros2_bridge.hpp"
#include "jetson_game_server/signaling/signaling_client.hpp"
#include "jetson_game_server/webrtc/webrtc_session_manager.hpp"

namespace {

std::vector<jgs::game::PlayerState> makeDefaultPlayers() {
  return {
    {"player_1", "robot_1"},
    {"player_2", "robot_2"},
    {"player_3", "robot_3"},
    {"player_4", "robot_4"}
  };
}

void printJson(const nlohmann::json& message) {
  std::cout << message.dump() << '\n';
}

}  // namespace

int main(int argc, char** argv) {
  const std::string config_path = argc > 1 ? argv[1] : "config/game_server.yaml";

  try {
    const auto config = jgs::config::loadConfig(config_path);
    auto transport = std::make_shared<jgs::signaling::MockSignalingTransport>();

    jgs::signaling::SignalingClient signaling_client(config, transport);
    jgs::media::MediaIngestManager media_manager(config.robot_streams);
    jgs::ros2_bridge::MockROS2Bridge ros2_bridge;
    jgs::game::GameMaster game_master(config.room_id, makeDefaultPlayers(), config.turn_timeout_ms);
    jgs::referee::MockRefereeEventBridge referee_bridge;
    jgs::webrtc::WebRTCSessionManager session_manager(media_manager);

    std::unordered_map<std::string, std::string> session_to_player;

    game_master.setRos2Bridge(&ros2_bridge);
    game_master.setEventSink([&](const nlohmann::json& message) {
      for (const auto& [session_id, _] : session_to_player) {
        session_manager.sendServerMessage(session_id, message);
      }
    });

    const auto handle_client_payload = [&](const std::string& session_id, const std::string& payload) {
      const auto player_it = session_to_player.find(session_id);
      if (player_it == session_to_player.end()) {
        session_manager.sendServerMessage(session_id, jgs::game::makeErrorResponse("unknown_session", "session is not bound to a player"));
        return;
      }

      const auto parsed = jgs::game::parseClientMessage(payload);
      if (parsed.error.has_value()) {
        session_manager.sendServerMessage(session_id, jgs::game::makeErrorResponse(parsed.error->code, parsed.error->message));
        return;
      }

      if (std::holds_alternative<jgs::game::CameraSelectAction>(*parsed.action)) {
        const auto& select = std::get<jgs::game::CameraSelectAction>(*parsed.action);
        if (!session_manager.selectSource(session_id, select.source)) {
          session_manager.sendServerMessage(session_id, jgs::game::makeErrorResponse("unknown_source", "camera source is not available"));
          return;
        }
      }

      const auto result = game_master.handleAction(player_it->second, *parsed.action);
      for (const auto& message : result.outbound_messages) {
        session_manager.sendServerMessage(session_id, message);
      }
    };

    referee_bridge.setCallback([&](const jgs::referee::HitEvent& event) {
      const auto result = game_master.applyHit(event);
      for (const auto& message : result.outbound_messages) {
        printJson(message);
      }
    });

    session_manager.setCallbacks({
      .on_answer_ready = [&](const std::string& session_id, const std::string& sdp) {
        signaling_client.sendAnswer(session_id, sdp);
      },
      .on_local_ice_candidate = [&](const jgs::signaling::IceCandidate& candidate) {
        signaling_client.sendLocalIce(candidate);
      },
      .on_outbound_data = [&](const std::string&, const std::string& payload) {
        std::cout << "data_channel " << payload << '\n';
      },
      .on_inbound_data = handle_client_payload,
      .on_error = [&](const std::string& session_id, const std::string& code, const std::string& message) {
        signaling_client.sendError(code, message, session_id);
      }
    });

    signaling_client.setCallbacks({
      .on_session_create = [&](const jgs::signaling::SessionCreate& create) {
        session_to_player[create.session_id] = create.player_id;
        session_manager.createSession(create.session_id, create.viewer_id, create.player_id);
        signaling_client.sendSessionReady(create.session_id, create.player_id);
      },
      .on_session_close = [&](const jgs::signaling::SessionClose& close) {
        session_manager.closeSession(close.session_id);
        session_to_player.erase(close.session_id);
        signaling_client.sendSessionClosed(close.session_id, close.reason);
      },
      .on_offer = [&](const jgs::signaling::WebRtcOffer& offer) {
        session_manager.handleOffer(offer.session_id, offer.sdp);
      },
      .on_remote_ice = [&](const jgs::signaling::IceCandidate& candidate) {
        session_manager.handleRemoteIce(candidate);
      },
      .on_error = [&](const std::string& error) {
        jgs::common::Logger::log(jgs::common::LogLevel::kError, "signaling", error);
      }
    });

    signaling_client.start();
    auto now = std::chrono::steady_clock::now();
    signaling_client.tick(now);
    signaling_client.tick(now + std::chrono::milliseconds(config.heartbeat_interval_ms + 1));

    if (config.demo_mode) {
      for (int i = 1; i <= 4; ++i) {
        const auto session_id = "demo-session-" + std::to_string(i);
        transport->injectIncoming({
          {"type", "session.create"},
          {"session_id", session_id},
          {"viewer_id", "viewer-" + std::to_string(i)},
          {"player_id", "player_" + std::to_string(i)}
        });
        transport->injectIncoming({
          {"type", "webrtc.offer"},
          {"session_id", session_id},
          {"sdp", "v=0\no=- 0 0 IN IP4 127.0.0.1\ns=demo-offer\n"}
        });
        session_manager.receiveClientMessage(session_id, R"({"type":"ready"})");
      }

      transport->injectIncoming({
        {"type", "webrtc.ice_candidate"},
        {"session_id", "demo-session-1"},
        {"candidate", "candidate:1 1 udp 2122260223 127.0.0.1 6000 typ host"},
        {"mid", "0"},
        {"mline_index", 0}
      });

      referee_bridge.injectHit({"player_1", "player_2", 35});
      session_manager.receiveClientMessage("demo-session-1", R"({"type":"aim","yaw":10.0,"pitch":2.5})");
      session_manager.receiveClientMessage("demo-session-1", R"({"type":"fire","power":0.82,"weapon":"basic"})");
      session_manager.receiveClientMessage("demo-session-1", R"({"type":"camera_select","source":"robot_2"})");
      session_manager.receiveClientMessage("demo-session-1", R"({"type":"end_turn"})");
      session_manager.receiveClientMessage("demo-session-2", R"({"type":"ping","ts":123456})");
    }

    return 0;
  } catch (const std::exception& ex) {
    jgs::common::Logger::log(jgs::common::LogLevel::kError, "main", ex.what());
    return 1;
  }
}
