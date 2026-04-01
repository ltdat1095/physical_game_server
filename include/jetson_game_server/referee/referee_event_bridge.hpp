#pragma once

#include <functional>
#include <string>

namespace jgs::referee {

struct HitEvent {
  std::string attacker_player_id;
  std::string target_player_id;
  int damage{0};
};

class MockRefereeEventBridge {
public:
  using Callback = std::function<void(const HitEvent&)>;

  void setCallback(Callback callback);
  void injectHit(const HitEvent& event) const;

private:
  Callback callback_;
};

}  // namespace jgs::referee
