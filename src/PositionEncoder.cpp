#include "PositionEncoder.h"
#include <algorithm>

namespace {
int piecePlane(const Piece& piece) {
    const int colorOffset = piece.getColor() == Color::White ? 0 : 6;
    return colorOffset + static_cast<int>(piece.getType());
}

int offset(int plane, int square) {
    return plane * PositionEncoder::BoardSize + square;
}
}

std::vector<float> PositionEncoder::encode(const Position& position) const {
    std::vector<float> encoded(EncodedSize, 0.0F);

    for (int square = 0; square < BoardSize; ++square) {
        const std::optional<Piece> piece = position.getBoard().getPiece(square);
        if (piece.has_value()) {
            encoded[offset(piecePlane(*piece), square)] = 1.0F;
        }
    }

    const std::vector<bool> whiteAttacks = rules.getAllAttacks(position, Color::White);
    const std::vector<bool> blackAttacks = rules.getAllAttacks(position, Color::Black);
    for (int square = 0; square < BoardSize; ++square) {
        encoded[offset(WhiteAttackPlane, square)] = whiteAttacks[square] ? 1.0F : 0.0F;
        encoded[offset(BlackAttackPlane, square)] = blackAttacks[square] ? 1.0F : 0.0F;
    }

    const float sideToMove = position.getMoveSide() == Color::White ? 1.0F : 0.0F;
    for (int square = 0; square < BoardSize; ++square) {
        encoded[offset(SideToMovePlane, square)] = sideToMove;
    }

    const CastlingRights& rights = position.getCastlingRights();
    const auto encodeRookRight = [&](Color color, CastleSide side, int plane) {
        const std::optional<int> rookSquare = rights.getRookSquare(color, side);
        if (rookSquare.has_value() && *rookSquare >= 0 && *rookSquare < BoardSize) {
            encoded[offset(plane, *rookSquare)] = 1.0F;
        }
    };

    encodeRookRight(Color::White, CastleSide::GFile, WhiteGSideRookPlane);
    encodeRookRight(Color::White, CastleSide::CFile, WhiteCSideRookPlane);
    encodeRookRight(Color::Black, CastleSide::GFile, BlackGSideRookPlane);
    encodeRookRight(Color::Black, CastleSide::CFile, BlackCSideRookPlane);

    const std::optional<int> enPassant = position.getEnPassant();
    if (enPassant.has_value()) {
        encoded[offset(EnPassantPlane, *enPassant)] = 1.0F;
    }

    const float normalizedHalfmoveClock =
        static_cast<float>(std::min(position.getHalfMoveClock(), 100)) / 100.0F;
    for (int square = 0; square < BoardSize; ++square) {
        encoded[offset(HalfmoveClockPlane, square)] = normalizedHalfmoveClock;
    }

    return encoded;
}
