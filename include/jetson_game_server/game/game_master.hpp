#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "jetson_game_server/game/input_mapper.hpp"
#include "jetson_game_server/referee/referee_event_bridge.hpp"
#include "jetson_game_server/ros2/ros2_bridge.hpp"

namespace jgs::game {

enum class MatchPhase {
  kLobby,
  kInProgress,
  kFinished
};

struct PlayerState {
  std::string player_id;
  std::string robot_id;
  int hp{100};
  bool alive{true};
  bool ready{false};
};

struct ApplyResult {
  std::vector<nlohmann::json> outbound_messages;
  bool accepted{false};
};

class GameMaster {
public:
  GameMaster(std::string match_id, std::vector<PlayerState> players, std::int64_t turn_timeout_ms);

  void setRos2Bridge(ros2_bridge::IROS2Bridge* bridge);
  void setEventSink(std::function<void(const nlohmann::json&)> sink);

  ApplyResult handleAction(const std::string& player_id, const ClientAction& action);
  ApplyResult applyHit(const referee::HitEvent& event);

  const std::vector<PlayerState>& players() const;
  MatchPhase phase() const;
  std::optional<std::string> currentTurnPlayer() const;
  nlohmann::json snapshot() const;

private:
  PlayerState* findPlayer(const std::string& player_id);
  const PlayerState* findPlayer(const std::string& player_id) const;
  bool allPlayersReady() const;
  int aliveCount() const;
  void startMatch(std::vector<nlohmann::json>& outbound);
  void finishMatch(std::vector<nlohmann::json>& outbound);
  void advanceTurn(std::vector<nlohmann::json>& outbound);
  void publish(const nlohmann::json& message, std::vector<nlohmann::json>& outbound) const;
  bool isCurrentPlayer(const std::string& player_id) const;

  std::string match_id_;
  std::vector<PlayerState> players_;
  std::int64_t turn_timeout_ms_{0};
  MatchPhase phase_{MatchPhase::kLobby};
  std::optional<std::size_t> current_turn_index_;
  ros2_bridge::IROS2Bridge* ros2_bridge_{nullptr};
  std::function<void(const nlohmann::json&)> event_sink_;
};

}  // namespace jgs::game
