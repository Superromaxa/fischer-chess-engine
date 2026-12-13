#ifndef CHESS_RULES_H
#define CHESS_RULES_H

#include <vector>
#include "Move.h"
#include "Position.h"

enum class PositionStatus {
    Invalid,
    Ongoing,
    Check,
    Checkmate,
    Stalemate
};

class Rules {
public:
    bool isSquareAttacked(const Position& position, int square, Color attackerColor) const;
    std::vector<bool> getAllAttacks(const Position& position, Color attackerColor) const;
    bool isInCheck(const Position& position, Color color) const;
    std::vector<Move> generatePseudoLegalMoves(const Position&) const;
    std::vector<Move> generateLegalMoves(const Position&) const;
    bool isLegalMove(const Position&, const Move&) const;
    bool isCheckmate(const Position& position) const;
    bool isStalemate(const Position& position) const;
    PositionStatus getStatus(const Position&) const;
};


#endif //CHESS_RULES_H
