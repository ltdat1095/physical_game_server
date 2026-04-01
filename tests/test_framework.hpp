#pragma once

#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

inline std::vector<std::pair<std::string, std::function<void()>>>& testRegistry() {
  static std::vector<std::pair<std::string, std::function<void()>>> registry;
  return registry;
}

struct TestRegistration {
  TestRegistration(std::string name, std::function<void()> fn) {
    testRegistry().push_back({std::move(name), std::move(fn)});
  }
};

#define TEST_CASE(name)                         \
  void name();                                 \
  static TestRegistration reg_##name(#name, name); \
  void name()

#define REQUIRE(condition)                                                          \
  do {                                                                              \
    if (!(condition)) {                                                             \
      throw std::runtime_error(std::string("requirement failed: ") + #condition);   \
    }                                                                               \
  } while (false)
