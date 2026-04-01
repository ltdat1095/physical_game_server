cmake_minimum_required(VERSION 3.22)

project(jetson_game_server VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(JGS_ENABLE_ROS2 "Build ROS2 integration stubs requiring rclcpp" OFF)
option(JGS_ENABLE_GSTREAMER "Build GStreamer integration stubs requiring gstreamer" OFF)

find_package(nlohmann_json REQUIRED)
find_package(yaml-cpp REQUIRED)

add_library(jetson_game_server_lib
  src/common/logger.cpp
  src/config/app_config.cpp
  src/signaling/protocol.cpp
  src/signaling/signaling_client.cpp
  src/media/media_ingest_manager.cpp
  src/ros2/ros2_bridge.cpp
  src/game/input_mapper.cpp
  src/game/game_master.cpp
  src/referee/referee_event_bridge.cpp
  src/webrtc/webrtc_session_manager.cpp
)

target_include_directories(jetson_game_server_lib
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(jetson_game_server_lib
  PUBLIC
    nlohmann_json::nlohmann_json
    yaml-cpp
)

target_compile_options(jetson_game_server_lib
  PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

if(JGS_ENABLE_ROS2)
  target_compile_definitions(jetson_game_server_lib PUBLIC JGS_ENABLE_ROS2=1)
endif()

if(JGS_ENABLE_GSTREAMER)
  target_compile_definitions(jetson_game_server_lib PUBLIC JGS_ENABLE_GSTREAMER=1)
endif()

add_executable(jetson_game_server src/main.cpp)
target_link_libraries(jetson_game_server PRIVATE jetson_game_server_lib)

enable_testing()

add_executable(jetson_game_server_tests
  tests/test_main.cpp
  tests/test_game_master.cpp
  tests/test_protocol.cpp
)
target_link_libraries(jetson_game_server_tests PRIVATE jetson_game_server_lib)
add_test(NAME jetson_game_server_tests COMMAND jetson_game_server_tests)
