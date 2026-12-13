#include <iostream>
#include "Game.h"

int main() {
    const Game game;
    std::cout << "Legal moves in the initial position: "
              << game.getLegalMoves().size() << '\n';
    return 0;
}
