#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace jgs::config {

struct MediaSourceConfig {
  std::string id;
  std::string kind;
  std::string uri;
};

struct Ros2Config {
  std::string command_topic;
  std::string match_state_topic;
  std::string telemetry_topic;
  std::string referee_topic;
};

struct AppConfig {
  std::string jetson_id;
  std::string room_id;
  bool demo_mode{true};
  std::int64_t turn_timeout_ms{30000};
  std::string signal_url;
  std::int64_t heartbeat_interval_ms{5000};
  std::int64_t reconnect_initial_ms{1000};
  std::int64_t reconnect_max_ms{16000};
  std::vector<std::string> ice_servers;
  std::vector<MediaSourceConfig> robot_streams;
  Ros2Config ros2;
};

AppConfig loadConfig(const std::string& path);

}  // namespace jgs::config
