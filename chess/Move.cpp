#include "Move.h"

Move::Move(int from, int to, MoveType mt, std::optional<PieceType> promotion)
    : indexFrom(from), indexTo(to), moveType(mt), promotionType(promotion) {}

int Move::getFrom() const {
    return indexFrom;
}

int Move::getTo() const {
    return indexTo;
}

MoveType Move::getMoveType() const {
    return moveType;
}

std::optional<PieceType> Move::getPromotionType() const {
    return promotionType;
}

bool Move::operator==(const Move& other) const {
    return indexFrom == other.getFrom() && indexTo == other.getTo()
        && moveType == other.getMoveType() && promotionType == other.getPromotionType();
}