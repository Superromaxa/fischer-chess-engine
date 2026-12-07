cmake_minimum_required(VERSION 3.20)
project(chess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(chess_core
        Piece.cpp
        Board.cpp
        Move.cpp
        Position.cpp
        Rules.cpp
        Game.cpp)

target_include_directories(chess_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(Board_tests Board_tests.cpp)
target_link_libraries(Board_tests PRIVATE chess_core)

add_executable(Position_tests Position_tests.cpp)
target_link_libraries(Position_tests PRIVATE chess_core)

add_executable(Rules_tests Rules_tests.cpp)
target_link_libraries(Rules_tests PRIVATE chess_core)

enable_testing()
add_test(NAME Board_tests COMMAND Board_tests)
add_test(NAME Position_tests COMMAND Position_tests)
add_test(NAME Rules_tests COMMAND Rules_tests)
