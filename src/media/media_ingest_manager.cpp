#include "jetson_game_server/media/media_ingest_manager.hpp"

namespace jgs::media {

MediaIngestManager::MediaIngestManager(const std::vector<config::MediaSourceConfig>& sources) {
  for (const auto& source : sources) {
    sources_.emplace(source.id, MediaTrackInfo{
      .source_id = source.id,
      .kind = source.kind,
      .uri = source.uri,
      .is_mock = source.kind == "test"
    });
  }
}

std::vector<MediaTrackInfo> MediaIngestManager::listSources() const {
  std::vector<MediaTrackInfo> result;
  result.reserve(sources_.size());
  for (const auto& [_, source] : sources_) {
    result.push_back(source);
  }
  return result;
}

std::optional<MediaTrackInfo> MediaIngestManager::findSource(const std::string& source_id) const {
  const auto it = sources_.find(source_id);
  if (it == sources_.end()) {
    return std::nullopt;
  }
  return it->second;
}

bool MediaIngestManager::assignSourceToSession(const std::string& session_id, const std::string& source_id) {
  if (!sources_.contains(source_id)) {
    return false;
  }
  session_sources_[session_id] = source_id;
  return true;
}

std::optional<MediaTrackInfo> MediaIngestManager::sourceForSession(const std::string& session_id) const {
  const auto it = session_sources_.find(session_id);
  if (it == session_sources_.end()) {
    return std::nullopt;
  }
  return findSource(it->second);
}

}  // namespace jgs::media
