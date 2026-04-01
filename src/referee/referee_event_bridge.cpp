#include "jetson_game_server/referee/referee_event_bridge.hpp"

namespace jgs::referee {

void MockRefereeEventBridge::setCallback(Callback callback) {
  callback_ = std::move(callback);
}

void MockRefereeEventBridge::injectHit(const HitEvent& event) const {
  if (callback_) {
    callback_(event);
  }
}

}  // namespace jgs::referee
