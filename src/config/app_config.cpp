#include "jetson_game_server/config/app_config.hpp"

#include <stdexcept>

#include <yaml-cpp/yaml.h>

namespace jgs::config {

AppConfig loadConfig(const std::string& path) {
  const YAML::Node root = YAML::LoadFile(path);

  AppConfig config;
  config.jetson_id = root["jetson_id"].as<std::string>();
  config.room_id = root["room_id"].as<std::string>();
  config.demo_mode = root["demo_mode"].as<bool>(true);
  config.turn_timeout_ms = root["turn_timeout_ms"].as<std::int64_t>(30000);
  config.signal_url = root["signal_url"].as<std::string>();
  config.heartbeat_interval_ms = root["heartbeat_interval_ms"].as<std::int64_t>(5000);
  config.reconnect_initial_ms = root["reconnect_initial_ms"].as<std::int64_t>(1000);
  config.reconnect_max_ms = root["reconnect_max_ms"].as<std::int64_t>(16000);

  if (root["ice_servers"]) {
    for (const auto& item : root["ice_servers"]) {
      config.ice_servers.push_back(item.as<std::string>());
    }
  }

  if (!root["robot_streams"]) {
    throw std::runtime_error("robot_streams is required");
  }

  for (const auto& item : root["robot_streams"]) {
    MediaSourceConfig source;
    source.id = item["id"].as<std::string>();
    source.kind = item["kind"].as<std::string>();
    source.uri = item["uri"].as<std::string>();
    config.robot_streams.push_back(source);
  }

  if (root["ros2"]) {
    config.ros2.command_topic = root["ros2"]["command_topic"].as<std::string>("/gunbound/robot_commands");
    config.ros2.match_state_topic = root["ros2"]["match_state_topic"].as<std::string>("/gunbound/match_state");
    config.ros2.telemetry_topic = root["ros2"]["telemetry_topic"].as<std::string>("/gunbound/telemetry");
    config.ros2.referee_topic = root["ros2"]["referee_topic"].as<std::string>("/gunbound/referee_hit");
  }

  return config;
}

}  // namespace jgs::config
