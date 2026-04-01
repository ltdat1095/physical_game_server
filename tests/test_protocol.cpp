#include "jetson_game_server/game/input_mapper.hpp"
#include "jetson_game_server/signaling/protocol.hpp"
#include "test_framework.hpp"

namespace {

TEST_CASE(protocol_parses_signaling_messages) {
  const auto create = jgs::signaling::parseIncomingMessage({
    {"type", "session.create"},
    {"session_id", "s1"},
    {"viewer_id", "v1"},
    {"player_id", "player_1"}
  });
  REQUIRE(create.type == jgs::signaling::IncomingType::kSessionCreate);
  REQUIRE(create.session_create->player_id == "player_1");

  const auto offer = jgs::signaling::parseIncomingMessage({
    {"type", "webrtc.offer"},
    {"session_id", "s1"},
    {"sdp", "v=0"}
  });
  REQUIRE(offer.type == jgs::signaling::IncomingType::kWebRtcOffer);
  REQUIRE(offer.offer->sdp == "v=0");

  const auto ice = jgs::signaling::parseIncomingMessage({
    {"type", "webrtc.ice_candidate"},
    {"session_id", "s1"},
    {"candidate", "candidate:1"},
    {"mid", "0"},
    {"mline_index", 0}
  });
  REQUIRE(ice.type == jgs::signaling::IncomingType::kIceCandidate);
  REQUIRE(ice.ice_candidate->candidate == "candidate:1");
}

TEST_CASE(protocol_parses_browser_inputs) {
  const auto ready = jgs::game::parseClientMessage(R"({"type":"ready"})");
  REQUIRE(ready.action.has_value());

  const auto fire = jgs::game::parseClientMessage(R"({"type":"fire","power":0.82,"weapon":"basic"})");
  REQUIRE(fire.action.has_value());
  REQUIRE(std::holds_alternative<jgs::game::FireAction>(*fire.action));

  const auto invalid = jgs::game::parseClientMessage(R"({"type":"fire","power":0.82})");
  REQUIRE(invalid.error.has_value());
  REQUIRE(invalid.error->code == "invalid_request");
}

}  // namespace
