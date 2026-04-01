#pragma once

#include <string>

namespace jgs::common {

enum class LogLevel {
  kDebug,
  kInfo,
  kWarn,
  kError
};

class Logger {
public:
  static void log(LogLevel level, const std::string& component, const std::string& message);
};

}  // namespace jgs::common
