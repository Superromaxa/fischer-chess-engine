#ifndef CHESS_MOVE_H
#define CHESS_MOVE_H

#include <optional>
#include "Piece.h"

enum class MoveType {
    Basic,
    Capture,
    DoublePush,
    EnPassant,
    CastleToGFile,
    CastleToCFile,
    Promotion,
    PromotionCapture
};

class Move {
private:
    int indexFrom;
    int indexTo;
    MoveType moveType;
    std::optional<PieceType> promotionType;

public:
    Move(int from, int to, MoveType mt, std::optional<PieceType> promotion = std::nullopt);
    int getFrom() const;
    int getTo() const;
    MoveType getMoveType() const;
    std::optional<PieceType> getPromotionType() const;
    bool operator==(const Move& other) const;
};


#endif //CHESS_MOVE_H
