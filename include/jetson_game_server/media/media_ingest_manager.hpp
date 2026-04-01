#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "jetson_game_server/config/app_config.hpp"

namespace jgs::media {

struct MediaTrackInfo {
  std::string source_id;
  std::string kind;
  std::string uri;
  bool is_mock{false};
};

class MediaIngestManager {
public:
  explicit MediaIngestManager(const std::vector<config::MediaSourceConfig>& sources);

  std::vector<MediaTrackInfo> listSources() const;
  std::optional<MediaTrackInfo> findSource(const std::string& source_id) const;
  bool assignSourceToSession(const std::string& session_id, const std::string& source_id);
  std::optional<MediaTrackInfo> sourceForSession(const std::string& session_id) const;

private:
  std::unordered_map<std::string, MediaTrackInfo> sources_;
  std::unordered_map<std::string, std::string> session_sources_;
};

}  // namespace jgs::media
