#include "jetson_game_server/game/game_master.hpp"

#include <algorithm>

namespace jgs::game {
namespace {

std::string phaseName(const MatchPhase phase) {
  switch (phase) {
    case MatchPhase::kLobby:
      return "lobby";
    case MatchPhase::kInProgress:
      return "in_progress";
    case MatchPhase::kFinished:
      return "finished";
  }
  return "unknown";
}

bool shouldBroadcast(const nlohmann::json& message) {
  const auto type = message.value("type", "");
  return type == "match_state" || type == "turn_state" || type == "hp_update" || type == "match_ended";
}

}  // namespace

GameMaster::GameMaster(std::string match_id, std::vector<PlayerState> players, const std::int64_t turn_timeout_ms)
    : match_id_(std::move(match_id)), players_(std::move(players)), turn_timeout_ms_(turn_timeout_ms) {}

void GameMaster::setRos2Bridge(ros2_bridge::IROS2Bridge* bridge) {
  ros2_bridge_ = bridge;
}

void GameMaster::setEventSink(std::function<void(const nlohmann::json&)> sink) {
  event_sink_ = std::move(sink);
}

ApplyResult GameMaster::handleAction(const std::string& player_id, const ClientAction& action) {
  ApplyResult result;

  auto emitError = [&result](const std::string& code, const std::string& message) {
    result.outbound_messages.push_back({
      {"type", "error"},
      {"code", code},
      {"message", message}
    });
  };

  const auto* player = findPlayer(player_id);
  if (player == nullptr) {
    emitError("unknown_player", "player is not registered for this match");
    return result;
  }

  if (std::holds_alternative<ReadyAction>(action)) {
    auto* mutable_player = findPlayer(player_id);
    mutable_player->ready = true;
    publish({
      {"type", "ack"},
      {"action", "ready"},
      {"player_id", player_id}
    }, result.outbound_messages);
    if (allPlayersReady() && phase_ == MatchPhase::kLobby) {
      startMatch(result.outbound_messages);
    }
    result.accepted = true;
    return result;
  }

  if (std::holds_alternative<PingAction>(action)) {
    const auto ping = std::get<PingAction>(action);
    publish({
      {"type", "pong"},
      {"ts", ping.ts}
    }, result.outbound_messages);
    result.accepted = true;
    return result;
  }

  if (std::holds_alternative<CameraSelectAction>(action)) {
    const auto camera = std::get<CameraSelectAction>(action);
    publish({
      {"type", "ack"},
      {"action", "camera_select"},
      {"player_id", player_id},
      {"source", camera.source}
    }, result.outbound_messages);
    result.accepted = true;
    return result;
  }

  if (phase_ != MatchPhase::kInProgress) {
    emitError("match_not_running", "match has not started");
    return result;
  }

  if (!isCurrentPlayer(player_id)) {
    emitError("not_your_turn", "only the active player can act");
    return result;
  }

  if (std::holds_alternative<AimAction>(action)) {
    const auto aim = std::get<AimAction>(action);
    if (ros2_bridge_ != nullptr) {
      ros2_bridge_->publishCommand({
        .player_id = player_id,
        .robot_id = player->robot_id,
        .action = "aim",
        .payload = {{"yaw", aim.yaw}, {"pitch", aim.pitch}}
      });
    }
    publish({
      {"type", "ack"},
      {"action", "aim"},
      {"player_id", player_id},
      {"yaw", aim.yaw},
      {"pitch", aim.pitch}
    }, result.outbound_messages);
    result.accepted = true;
    return result;
  }

  if (std::holds_alternative<FireAction>(action)) {
    const auto fire = std::get<FireAction>(action);
    if (ros2_bridge_ != nullptr) {
      ros2_bridge_->publishCommand({
        .player_id = player_id,
        .robot_id = player->robot_id,
        .action = "fire",
        .payload = {{"power", fire.power}, {"weapon", fire.weapon}}
      });
    }
    publish({
      {"type", "ack"},
      {"action", "fire"},
      {"player_id", player_id},
      {"power", fire.power},
      {"weapon", fire.weapon}
    }, result.outbound_messages);
    result.accepted = true;
    return result;
  }

  if (std::holds_alternative<EndTurnAction>(action)) {
    publish({
      {"type", "ack"},
      {"action", "end_turn"},
      {"player_id", player_id}
    }, result.outbound_messages);
    advanceTurn(result.outbound_messages);
    result.accepted = true;
    return result;
  }

  emitError("unsupported_action", "client action is not supported");
  return result;
}

ApplyResult GameMaster::applyHit(const referee::HitEvent& event) {
  ApplyResult result;
  auto* target = findPlayer(event.target_player_id);
  if (target == nullptr || !target->alive) {
    result.outbound_messages.push_back({
      {"type", "error"},
      {"code", "invalid_hit"},
      {"message", "target is not alive"}
    });
    return result;
  }

  target->hp = std::max(0, target->hp - event.damage);
  target->alive = target->hp > 0;

  publish({
    {"type", "hp_update"},
    {"target_player_id", event.target_player_id},
    {"attacker_player_id", event.attacker_player_id},
    {"damage", event.damage},
    {"remaining_hp", target->hp},
    {"alive", target->alive}
  }, result.outbound_messages);

  if (phase_ == MatchPhase::kInProgress && aliveCount() <= 1) {
    finishMatch(result.outbound_messages);
  }

  result.accepted = true;
  return result;
}

const std::vector<PlayerState>& GameMaster::players() const {
  return players_;
}

MatchPhase GameMaster::phase() const {
  return phase_;
}

std::optional<std::string> GameMaster::currentTurnPlayer() const {
  if (!current_turn_index_.has_value()) {
    return std::nullopt;
  }
  return players_.at(*current_turn_index_).player_id;
}

nlohmann::json GameMaster::snapshot() const {
  nlohmann::json players = nlohmann::json::array();
  for (const auto& player : players_) {
    players.push_back({
      {"player_id", player.player_id},
      {"robot_id", player.robot_id},
      {"hp", player.hp},
      {"alive", player.alive},
      {"ready", player.ready}
    });
  }

  return {
    {"type", "match_state"},
    {"match_id", match_id_},
    {"phase", phaseName(phase_)},
    {"turn_timeout_ms", turn_timeout_ms_},
    {"current_turn_player_id", currentTurnPlayer().value_or("")},
    {"players", players}
  };
}

PlayerState* GameMaster::findPlayer(const std::string& player_id) {
  auto it = std::find_if(players_.begin(), players_.end(), [&](const PlayerState& player) {
    return player.player_id == player_id;
  });
  return it == players_.end() ? nullptr : &(*it);
}

const PlayerState* GameMaster::findPlayer(const std::string& player_id) const {
  auto it = std::find_if(players_.begin(), players_.end(), [&](const PlayerState& player) {
    return player.player_id == player_id;
  });
  return it == players_.end() ? nullptr : &(*it);
}

bool GameMaster::allPlayersReady() const {
  return std::all_of(players_.begin(), players_.end(), [](const PlayerState& player) { return player.ready; });
}

int GameMaster::aliveCount() const {
  return static_cast<int>(std::count_if(players_.begin(), players_.end(), [](const PlayerState& player) {
    return player.alive;
  }));
}

void GameMaster::startMatch(std::vector<nlohmann::json>& outbound) {
  phase_ = MatchPhase::kInProgress;
  current_turn_index_ = 0;
  publish(snapshot(), outbound);
  publish({
    {"type", "turn_state"},
    {"current_player_id", players_.front().player_id},
    {"turn_timeout_ms", turn_timeout_ms_}
  }, outbound);
}

void GameMaster::finishMatch(std::vector<nlohmann::json>& outbound) {
  phase_ = MatchPhase::kFinished;
  const auto winner_it = std::find_if(players_.begin(), players_.end(), [](const PlayerState& player) {
    return player.alive;
  });
  publish(snapshot(), outbound);
  publish({
    {"type", "match_ended"},
    {"winner_player_id", winner_it == players_.end() ? "" : winner_it->player_id}
  }, outbound);
}

void GameMaster::advanceTurn(std::vector<nlohmann::json>& outbound) {
  if (!current_turn_index_.has_value()) {
    return;
  }

  std::size_t next = *current_turn_index_;
  for (std::size_t step = 0; step < players_.size(); ++step) {
    next = (next + 1) % players_.size();
    if (players_.at(next).alive) {
      current_turn_index_ = next;
      publish({
        {"type", "turn_state"},
        {"current_player_id", players_.at(next).player_id},
        {"turn_timeout_ms", turn_timeout_ms_}
      }, outbound);
      publish(snapshot(), outbound);
      return;
    }
  }
}

void GameMaster::publish(const nlohmann::json& message, std::vector<nlohmann::json>& outbound) const {
  outbound.push_back(message);
  if (event_sink_ && shouldBroadcast(message)) {
    event_sink_(message);
  }
  if (ros2_bridge_ != nullptr && message.value("type", "") == "match_state") {
    ros2_bridge_->publishMatchState(message);
  }
}

bool GameMaster::isCurrentPlayer(const std::string& player_id) const {
  return currentTurnPlayer().has_value() && currentTurnPlayer().value() == player_id;
}

}  // namespace jgs::game
