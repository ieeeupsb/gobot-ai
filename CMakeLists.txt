cmake_minimum_required(VERSION 3.16)

project(gobot-ai LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(gobot_core
    board/board.cpp
    engine/game_state.cpp
    ai/random_player.cpp
    ai/mcts.cpp
)
target_include_directories(gobot_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(gobot_core PUBLIC -Wall -Wextra)

add_executable(gobot main.cpp)
target_link_libraries(gobot PRIVATE gobot_core)

enable_testing()
add_executable(gobot_tests
    tests/test_main.cpp
    tests/test_board.cpp
    tests/test_stone.cpp
)
target_link_libraries(gobot_tests PRIVATE gobot_core)
add_test(NAME board_tests COMMAND gobot_tests -ts=board)
add_test(NAME stone_tests COMMAND gobot_tests -ts=stone)
