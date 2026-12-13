cmake_minimum_required(VERSION 3.20)
project(chess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(chess_core
        src/Piece.cpp
        src/Board.cpp
        src/Move.cpp
        src/Position.cpp
        src/Rules.cpp
        src/Game.cpp
        src/PositionEncoder.cpp
        src/MoveEncoder.cpp)

add_library(chess::core ALIAS chess_core)

target_include_directories(chess_core
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(chess_run run/main.cpp)
target_link_libraries(chess_run PRIVATE chess::core)

function(add_chess_test target)
    add_executable(${target} tests/${target}.cpp)
    target_link_libraries(${target} PRIVATE chess::core)
    add_test(NAME ${target} COMMAND ${target})
endfunction()

enable_testing()
add_chess_test(Board_tests)
add_chess_test(Position_tests)
add_chess_test(Rules_tests)
add_chess_test(Game_tests)
add_chess_test(PositionEncoder_tests)
add_chess_test(MoveEncoder_tests)
