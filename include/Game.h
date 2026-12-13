#ifndef CHESS_GAME_H
#define CHESS_GAME_H

#include "Position.h"
#include "Rules.h"
#include <string>
#include <unordered_map>
#include <vector>

enum class GameStatus {
    Ongoing,
    WhiteWon,
    BlackWon,
    DrawByStalemate,
    DrawByRepetition,
    DrawByFiftyMoveRule,
    DrawByInsufficientMaterial,
    Invalid
};

class Game {
private:
    Position position;
    Rules rules;
    std::vector<Move> moveHistory;
    std::unordered_map<std::string, int> states;
    GameStatus gameStatus = GameStatus::Ongoing;

    void updateStatus();

public:
    Game();
    Game(const Position& position);

    const Position& getPosition() const;
    std::vector<Move> getLegalMoves() const;
    bool makeMove(const Move&);
    GameStatus getResult() const;
    const std::vector<Move>& getMoveHistory() const;
};


#endif //CHESS_GAME_H
