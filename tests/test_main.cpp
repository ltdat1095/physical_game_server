#include <exception>
#include <iostream>
#include "test_framework.hpp"

int main() {
  int failures = 0;
  for (const auto& [name, test] : testRegistry()) {
    try {
      test();
      std::cout << "[PASS] " << name << '\n';
    } catch (const std::exception& ex) {
      ++failures;
      std::cerr << "[FAIL] " << name << ": " << ex.what() << '\n';
    }
  }
  return failures == 0 ? 0 : 1;
}
