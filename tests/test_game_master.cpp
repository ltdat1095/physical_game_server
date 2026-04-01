#include "jetson_game_server/game/game_master.hpp"
#include "jetson_game_server/ros2/ros2_bridge.hpp"
#include "test_framework.hpp"

namespace {

std::vector<jgs::game::PlayerState> players() {
  return {
    {"player_1", "robot_1"},
    {"player_2", "robot_2"},
    {"player_3", "robot_3"},
    {"player_4", "robot_4"}
  };
}

TEST_CASE(game_master_enforces_turns_and_hits) {
  jgs::ros2_bridge::MockROS2Bridge ros2;
  jgs::game::GameMaster game("room-a", players(), 30000);
  game.setRos2Bridge(&ros2);

  for (int i = 1; i <= 4; ++i) {
    const auto result = game.handleAction("player_" + std::to_string(i), jgs::game::ReadyAction{});
    REQUIRE(result.accepted);
  }

  REQUIRE(game.phase() == jgs::game::MatchPhase::kInProgress);
  REQUIRE(game.currentTurnPlayer().value() == "player_1");

  const auto wrong_turn = game.handleAction("player_2", jgs::game::AimAction{1.0, 2.0});
  REQUIRE(!wrong_turn.accepted);
  REQUIRE(wrong_turn.outbound_messages.front().at("code") == "not_your_turn");

  const auto aim = game.handleAction("player_1", jgs::game::AimAction{5.0, 1.0});
  REQUIRE(aim.accepted);
  REQUIRE(!ros2.commands().empty());
  REQUIRE(ros2.commands().back().action == "aim");

  const auto fire = game.handleAction("player_1", jgs::game::FireAction{0.9, "basic"});
  REQUIRE(fire.accepted);
  REQUIRE(ros2.commands().back().action == "fire");

  const auto hit = game.applyHit({"player_1", "player_2", 40});
  REQUIRE(hit.accepted);
  REQUIRE(hit.outbound_messages.front().at("type") == "hp_update");
  REQUIRE(game.players().at(1).hp == 60);

  const auto end_turn = game.handleAction("player_1", jgs::game::EndTurnAction{});
  REQUIRE(end_turn.accepted);
  REQUIRE(game.currentTurnPlayer().value() == "player_2");
}

TEST_CASE(game_master_finishes_when_one_player_alive) {
  jgs::game::GameMaster game("room-b", players(), 30000);
  for (int i = 1; i <= 4; ++i) {
    game.handleAction("player_" + std::to_string(i), jgs::game::ReadyAction{});
  }

  REQUIRE(game.phase() == jgs::game::MatchPhase::kInProgress);
  REQUIRE(game.applyHit({"player_1", "player_2", 100}).accepted);
  REQUIRE(game.applyHit({"player_1", "player_3", 100}).accepted);
  const auto result = game.applyHit({"player_1", "player_4", 100});
  REQUIRE(result.accepted);
  REQUIRE(game.phase() == jgs::game::MatchPhase::kFinished);
  REQUIRE(result.outbound_messages.back().at("type") == "match_ended");
  REQUIRE(result.outbound_messages.back().at("winner_player_id") == "player_1");
}

}  // namespace
