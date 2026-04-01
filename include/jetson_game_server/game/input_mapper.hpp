#pragma once

#include <optional>
#include <string>
#include <variant>

#include <nlohmann/json.hpp>

namespace jgs::game {

struct ReadyAction {};
struct EndTurnAction {};
struct AimAction {
  double yaw{0.0};
  double pitch{0.0};
};
struct FireAction {
  double power{0.0};
  std::string weapon;
};
struct CameraSelectAction {
  std::string source;
};
struct PingAction {
  std::int64_t ts{0};
};

using ClientAction = std::variant<ReadyAction, EndTurnAction, AimAction, FireAction, CameraSelectAction, PingAction>;

struct ParseError {
  std::string code;
  std::string message;
};

struct ParseResult {
  std::optional<ClientAction> action;
  std::optional<ParseError> error;
};

ParseResult parseClientMessage(const std::string& payload);
nlohmann::json makeErrorResponse(const std::string& code, const std::string& message);

}  // namespace jgs::game
