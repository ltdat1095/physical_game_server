#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace jgs::ros2_bridge {

struct RobotCommand {
  std::string player_id;
  std::string robot_id;
  std::string action;
  nlohmann::json payload;
};

class IROS2Bridge {
public:
  virtual ~IROS2Bridge() = default;
  virtual void publishCommand(const RobotCommand& command) = 0;
  virtual void publishMatchState(const nlohmann::json& state) = 0;
};

class MockROS2Bridge final : public IROS2Bridge {
public:
  void publishCommand(const RobotCommand& command) override;
  void publishMatchState(const nlohmann::json& state) override;

  const std::vector<RobotCommand>& commands() const;
  const std::vector<nlohmann::json>& publishedStates() const;

private:
  std::vector<RobotCommand> commands_;
  std::vector<nlohmann::json> states_;
};

}  // namespace jgs::ros2_bridge
