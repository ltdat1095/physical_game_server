#include "jetson_game_server/game/input_mapper.hpp"

namespace jgs::game {
namespace {

template <typename T>
ParseResult invalid(const T& message) {
  ParseResult result;
  result.error = ParseError{"invalid_request", message};
  return result;
}

}  // namespace

ParseResult parseClientMessage(const std::string& payload) {
  try {
    const auto message = nlohmann::json::parse(payload);
    if (!message.contains("type") || !message.at("type").is_string()) {
      return invalid("missing type");
    }

    const auto type = message.at("type").get<std::string>();

    if (type == "ready") {
      ParseResult result;
      result.action = ReadyAction{};
      return result;
    }

    if (type == "end_turn") {
      ParseResult result;
      result.action = EndTurnAction{};
      return result;
    }

    if (type == "aim") {
      if (!message.contains("yaw") || !message.contains("pitch")) {
        return invalid("aim requires yaw and pitch");
      }
      ParseResult result;
      result.action = AimAction{message.at("yaw").get<double>(), message.at("pitch").get<double>()};
      return result;
    }

    if (type == "fire") {
      if (!message.contains("power") || !message.contains("weapon")) {
        return invalid("fire requires power and weapon");
      }
      ParseResult result;
      result.action = FireAction{message.at("power").get<double>(), message.at("weapon").get<std::string>()};
      return result;
    }

    if (type == "camera_select") {
      if (!message.contains("source")) {
        return invalid("camera_select requires source");
      }
      ParseResult result;
      result.action = CameraSelectAction{message.at("source").get<std::string>()};
      return result;
    }

    if (type == "ping") {
      if (!message.contains("ts")) {
        return invalid("ping requires ts");
      }
      ParseResult result;
      result.action = PingAction{message.at("ts").get<std::int64_t>()};
      return result;
    }

    return invalid("unsupported type: " + type);
  } catch (const std::exception& ex) {
    return invalid(ex.what());
  }
}

nlohmann::json makeErrorResponse(const std::string& code, const std::string& message) {
  return {
    {"type", "error"},
    {"code", code},
    {"message", message}
  };
}

}  // namespace jgs::game
