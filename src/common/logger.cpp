#include "jetson_game_server/common/logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>

namespace jgs::common {
namespace {

std::mutex& logMutex() {
  static std::mutex mutex;
  return mutex;
}

const char* toString(const LogLevel level) {
  switch (level) {
    case LogLevel::kDebug:
      return "DEBUG";
    case LogLevel::kInfo:
      return "INFO";
    case LogLevel::kWarn:
      return "WARN";
    case LogLevel::kError:
      return "ERROR";
  }
  return "UNKNOWN";
}

}  // namespace

void Logger::log(const LogLevel level, const std::string& component, const std::string& message) {
  const auto now = std::chrono::system_clock::now();
  const auto tt = std::chrono::system_clock::to_time_t(now);
  std::tm tm{};
#if defined(_WIN32)
  gmtime_s(&tm, &tt);
#else
  gmtime_r(&tt, &tm);
#endif

  std::ostringstream line;
  line << std::put_time(&tm, "%FT%TZ")
       << " level=" << toString(level)
       << " component=" << component
       << " msg=\"" << message << "\"";

  std::lock_guard<std::mutex> lock(logMutex());
  std::cout << line.str() << '\n';
}

}  // namespace jgs::common
