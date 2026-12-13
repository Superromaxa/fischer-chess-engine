#ifndef CHESS_MOVE_ENCODER_H
#define CHESS_MOVE_ENCODER_H

#include <optional>
#include <vector>
#include "Move.h"
#include "Position.h"
#include "Rules.h"

enum class MoveVariant {
    Normal,
    CastleToGFile,
    CastleToCFile,
    PromoteToQueen,
    PromoteToRook,
    PromoteToBishop,
    PromoteToKnight
};

class MoveEncoder {
public:
    static constexpr int BoardSize = 64;
    static constexpr int VariantCount = 7;
    static constexpr int ActionCount = BoardSize * BoardSize * VariantCount;

    int encode(const Move& move) const;
    std::optional<Move> decode(int action, const std::vector<Move>& legalMoves) const;
    std::vector<float> legalMoveMask(const std::vector<Move>& legalMoves) const;
    std::vector<float> legalMoveMask(const Position& position) const;

private:
    Rules rules;
};

#endif // CHESS_MOVE_ENCODER_H
