#include "MoveEncoder.h"
#include <stdexcept>

namespace {
MoveVariant promotionVariant(PieceType promotionType) {
    switch (promotionType) {
        case PieceType::Queen:
            return MoveVariant::PromoteToQueen;
        case PieceType::Rook:
            return MoveVariant::PromoteToRook;
        case PieceType::Bishop:
            return MoveVariant::PromoteToBishop;
        case PieceType::Knight:
            return MoveVariant::PromoteToKnight;
        default:
            throw std::invalid_argument("A pawn cannot promote to this piece type");
    }
}

MoveVariant moveVariant(const Move& move) {
    const bool hasPromotion = move.getPromotionType().has_value();

    switch (move.getMoveType()) {
        case MoveType::Basic:
        case MoveType::Capture:
        case MoveType::DoublePush:
        case MoveType::EnPassant:
            if (hasPromotion) {
                throw std::invalid_argument("A non-promotion move cannot contain a promotion piece");
            }
            return MoveVariant::Normal;

        case MoveType::CastleToGFile:
            if (hasPromotion) {
                throw std::invalid_argument("A castling move cannot contain a promotion piece");
            }
            return MoveVariant::CastleToGFile;

        case MoveType::CastleToCFile:
            if (hasPromotion) {
                throw std::invalid_argument("A castling move cannot contain a promotion piece");
            }
            return MoveVariant::CastleToCFile;

        case MoveType::Promotion:
        case MoveType::PromotionCapture:
            if (!hasPromotion) {
                throw std::invalid_argument("A promotion move must contain a promotion piece");
            }
            return promotionVariant(*move.getPromotionType());

        default:
            throw std::invalid_argument("Unknown move type");
    }
}
}

int MoveEncoder::encode(const Move& move) const {
    const int from = move.getFrom();
    const int to = move.getTo();
    if (from < 0 || from >= BoardSize || to < 0 || to >= BoardSize) {
        throw std::out_of_range("Move indices must be in the range [0, 63]");
    }

    const int variant = static_cast<int>(moveVariant(move));
    return (from * BoardSize + to) * VariantCount + variant;
}

std::optional<Move> MoveEncoder::decode(
    int action,
    const std::vector<Move>& legalMoves
    ) const {
    if (action < 0 || action >= ActionCount) {
        throw std::out_of_range("Action index is outside the policy space");
    }

    for (const Move& move : legalMoves) {
        if (encode(move) == action) {
            return move;
        }
    }
    return std::nullopt;
}

std::vector<float> MoveEncoder::legalMoveMask(const std::vector<Move>& legalMoves) const {
    std::vector<float> mask(ActionCount, 0.0F);
    for (const Move& move : legalMoves) {
        mask[encode(move)] = 1.0F;
    }
    return mask;
}

std::vector<float> MoveEncoder::legalMoveMask(const Position& position) const {
    return legalMoveMask(rules.generateLegalMoves(position));
}
