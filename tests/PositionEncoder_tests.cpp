#include <cassert>
#include <cmath>
#include "PositionEncoder.h"

namespace {
int offset(int plane, int square) {
    return plane * PositionEncoder::BoardSize + square;
}

int countOnesInPlane(const std::vector<float>& encoded, int plane) {
    int count = 0;
    for (int square = 0; square < PositionEncoder::BoardSize; ++square) {
        if (encoded[offset(plane, square)] == 1.0F) {
            ++count;
        }
    }
    return count;
}
}

void testPieceAndAttackPlanes() {
    Board board;
    assert(board.placePiece(Piece(Color::White, PieceType::Rook), 0));
    assert(board.placePiece(Piece(Color::White, PieceType::King), 4));
    assert(board.placePiece(Piece(Color::Black, PieceType::King), 60));
    Position position(board);

    PositionEncoder encoder;
    const std::vector<float> encoded = encoder.encode(position);

    assert(encoded.size() == PositionEncoder::EncodedSize);
    assert(encoded[offset(3, 0)] == 1.0F);
    assert(encoded[offset(5, 4)] == 1.0F);
    assert(encoded[offset(11, 60)] == 1.0F);
    assert(countOnesInPlane(encoded, 3) == 1);
    assert(countOnesInPlane(encoded, 5) == 1);
    assert(countOnesInPlane(encoded, 11) == 1);

    assert(encoded[offset(PositionEncoder::WhiteAttackPlane, 8)] == 1.0F);
    assert(encoded[offset(PositionEncoder::BlackAttackPlane, 52)] == 1.0F);
    assert(countOnesInPlane(encoded, PositionEncoder::SideToMovePlane) == 64);
}

void testStatePlanes() {
    Board board;
    assert(board.placePiece(Piece(Color::White, PieceType::Rook), 0));
    assert(board.placePiece(Piece(Color::White, PieceType::King), 4));
    assert(board.placePiece(Piece(Color::Black, PieceType::King), 60));
    assert(board.placePiece(Piece(Color::Black, PieceType::Rook), 63));
    const CastlingRights rights(std::nullopt, 0, 63, std::nullopt);
    Position position(board, Color::Black, rights, 25);

    PositionEncoder encoder;
    const std::vector<float> encoded = encoder.encode(position);

    assert(countOnesInPlane(encoded, PositionEncoder::SideToMovePlane) == 0);
    assert(encoded[offset(PositionEncoder::WhiteCSideRookPlane, 0)] == 1.0F);
    assert(encoded[offset(PositionEncoder::BlackGSideRookPlane, 63)] == 1.0F);
    assert(countOnesInPlane(encoded, PositionEncoder::WhiteGSideRookPlane) == 0);
    assert(countOnesInPlane(encoded, PositionEncoder::BlackCSideRookPlane) == 0);
    assert(std::abs(encoded[offset(PositionEncoder::HalfmoveClockPlane, 17)] - 0.25F) < 0.0001F);
}

void testEnPassantPlane() {
    Board board;
    assert(board.placePiece(Piece(Color::White, PieceType::King), 4));
    assert(board.placePiece(Piece(Color::White, PieceType::Pawn), 12));
    assert(board.placePiece(Piece(Color::Black, PieceType::King), 60));
    Position position(board);
    assert(position.applyMove(Move(12, 28, MoveType::DoublePush)));

    PositionEncoder encoder;
    const std::vector<float> encoded = encoder.encode(position);

    assert(encoded[offset(PositionEncoder::EnPassantPlane, 20)] == 1.0F);
    assert(countOnesInPlane(encoded, PositionEncoder::EnPassantPlane) == 1);
    assert(countOnesInPlane(encoded, PositionEncoder::SideToMovePlane) == 0);
}

int main() {
    testPieceAndAttackPlanes();
    testStatePlanes();
    testEnPassantPlane();
    return 0;
}
