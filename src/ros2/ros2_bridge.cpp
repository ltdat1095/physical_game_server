#include "jetson_game_server/ros2/ros2_bridge.hpp"

namespace jgs::ros2_bridge {

void MockROS2Bridge::publishCommand(const RobotCommand& command) {
  commands_.push_back(command);
}

void MockROS2Bridge::publishMatchState(const nlohmann::json& state) {
  states_.push_back(state);
}

const std::vector<RobotCommand>& MockROS2Bridge::commands() const {
  return commands_;
}

const std::vector<nlohmann::json>& MockROS2Bridge::publishedStates() const {
  return states_;
}

}  // namespace jgs::ros2_bridge
