#include <cassert>
#include <stdexcept>
#include <vector>
#include "MoveEncoder.h"

namespace {
int countLegalActions(const std::vector<float>& mask) {
    int count = 0;
    for (float value : mask) {
        if (value == 1.0F) {
            ++count;
        }
    }
    return count;
}

bool containsMove(const std::vector<Move>& moves, const Move& expected) {
    for (const Move& move : moves) {
        if (move == expected) {
            return true;
        }
    }
    return false;
}
}

void testActionLayout() {
    MoveEncoder encoder;

    const Move basic(1, 18, MoveType::Basic);
    const Move capture(1, 18, MoveType::Capture);
    const int expectedNormal = (1 * 64 + 18) * 7;
    assert(encoder.encode(basic) == expectedNormal);
    assert(encoder.encode(capture) == expectedNormal);

    assert(encoder.encode(Move(4, 6, MoveType::CastleToGFile)) ==
           (4 * 64 + 6) * 7 + 1);
    assert(encoder.encode(Move(4, 2, MoveType::CastleToCFile)) ==
           (4 * 64 + 2) * 7 + 2);

    const int promotionBase = (48 * 64 + 56) * 7;
    assert(encoder.encode(Move(48, 56, MoveType::Promotion, PieceType::Queen)) ==
           promotionBase + 3);
    assert(encoder.encode(Move(48, 56, MoveType::Promotion, PieceType::Rook)) ==
           promotionBase + 4);
    assert(encoder.encode(Move(48, 56, MoveType::Promotion, PieceType::Bishop)) ==
           promotionBase + 5);
    assert(encoder.encode(Move(48, 56, MoveType::Promotion, PieceType::Knight)) ==
           promotionBase + 6);
}

void testClassicalLegalMask() {
    Board board;
    const PieceType backRank[] = {
        PieceType::Rook,
        PieceType::Knight,
        PieceType::Bishop,
        PieceType::Queen,
        PieceType::King,
        PieceType::Bishop,
        PieceType::Knight,
        PieceType::Rook
    };
    for (int file = 0; file < 8; ++file) {
        assert(board.placePiece(Piece(Color::White, backRank[file]), file));
        assert(board.placePiece(Piece(Color::White, PieceType::Pawn), 8 + file));
        assert(board.placePiece(Piece(Color::Black, PieceType::Pawn), 48 + file));
        assert(board.placePiece(Piece(Color::Black, backRank[file]), 56 + file));
    }

    Position position(board, Color::White, CastlingRights(7, 0, 63, 56));
    MoveEncoder encoder;
    const std::vector<float> mask = encoder.legalMoveMask(position);

    assert(mask.size() == MoveEncoder::ActionCount);
    assert(countLegalActions(mask) == 20);
    assert(mask[encoder.encode(Move(12, 28, MoveType::DoublePush))] == 1.0F);
    assert(mask[encoder.encode(Move(12, 36, MoveType::Basic))] == 0.0F);
}

void testChess960CastlingDoesNotCollideWithKingMove() {
    Board board;
    assert(board.placePiece(Piece(Color::White, PieceType::King), 5));
    assert(board.placePiece(Piece(Color::White, PieceType::Rook), 7));
    assert(board.placePiece(Piece(Color::Black, PieceType::King), 60));
    Position position(
        board,
        Color::White,
        CastlingRights(7, std::nullopt, std::nullopt, std::nullopt)
    );

    Rules rules;
    const std::vector<Move> legalMoves = rules.generateLegalMoves(position);
    const Move kingMove(5, 6, MoveType::Basic);
    const Move castle(5, 6, MoveType::CastleToGFile);
    assert(containsMove(legalMoves, kingMove));
    assert(containsMove(legalMoves, castle));

    MoveEncoder encoder;
    assert(encoder.encode(kingMove) != encoder.encode(castle));
    const std::vector<float> mask = encoder.legalMoveMask(legalMoves);
    assert(mask[encoder.encode(kingMove)] == 1.0F);
    assert(mask[encoder.encode(castle)] == 1.0F);
    assert(encoder.decode(encoder.encode(kingMove), legalMoves) == kingMove);
    assert(encoder.decode(encoder.encode(castle), legalMoves) == castle);
}

void testPromotionsAndInvalidActions() {
    Board board;
    assert(board.placePiece(Piece(Color::White, PieceType::King), 4));
    assert(board.placePiece(Piece(Color::White, PieceType::Pawn), 48));
    assert(board.placePiece(Piece(Color::Black, PieceType::King), 60));
    Position position(board);

    Rules rules;
    const std::vector<Move> legalMoves = rules.generateLegalMoves(position);
    MoveEncoder encoder;
    const std::vector<float> mask = encoder.legalMoveMask(legalMoves);
    assert(countLegalActions(mask) == static_cast<int>(legalMoves.size()));
    for (PieceType type : {
             PieceType::Queen,
             PieceType::Rook,
             PieceType::Bishop,
             PieceType::Knight
         }) {
        const Move promotion(48, 56, MoveType::Promotion, type);
        assert(mask[encoder.encode(promotion)] == 1.0F);
        assert(encoder.decode(encoder.encode(promotion), legalMoves) == promotion);
    }

    assert(!encoder.decode(encoder.encode(Move(48, 40, MoveType::Basic)), legalMoves).has_value());

    bool outOfRangeThrown = false;
    try {
        encoder.decode(MoveEncoder::ActionCount, legalMoves);
    } catch (const std::out_of_range&) {
        outOfRangeThrown = true;
    }
    assert(outOfRangeThrown);

    bool invalidPromotionThrown = false;
    try {
        encoder.encode(Move(48, 56, MoveType::Promotion, PieceType::King));
    } catch (const std::invalid_argument&) {
        invalidPromotionThrown = true;
    }
    assert(invalidPromotionThrown);
}

int main() {
    testActionLayout();
    testClassicalLegalMask();
    testChess960CastlingDoesNotCollideWithKingMove();
    testPromotionsAndInvalidActions();
    return 0;
}
