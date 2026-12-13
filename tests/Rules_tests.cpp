#include <cassert>
#include <stdexcept>
#include <vector>
#include "Rules.h"

namespace {
bool containsMove(const std::vector<Move>& moves, const Move& expected) {
    for (const Move& move : moves) {
        if (move == expected) {
            return true;
        }
    }
    return false;
}

int countMovesOfType(const std::vector<Move>& moves, MoveType type) {
    int count = 0;
    for (const Move& move : moves) {
        if (move.getMoveType() == type) {
            ++count;
        }
    }
    return count;
}

Board classicalBoard() {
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
    return board;
}
}

void testSquareAttacked() {
    Rules rules;

    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 27);
        board.placePiece(Piece(Color::Black, PieceType::Pawn), 36);
        Position position(board);

        assert(rules.isSquareAttacked(position, 34, Color::White));
        assert(rules.isSquareAttacked(position, 27, Color::Black));
        assert(!rules.isSquareAttacked(position, 35, Color::White));
    }

    {
        Board board;
        board.placePiece(Piece(Color::Black, PieceType::Knight), 18);
        board.placePiece(Piece(Color::Black, PieceType::King), 36);
        Position position(board);

        assert(rules.isSquareAttacked(position, 35, Color::Black));
        assert(rules.isSquareAttacked(position, 27, Color::Black));
        assert(!rules.isSquareAttacked(position, 27, Color::White));
    }

    {
        Board board;
        board.placePiece(Piece(Color::Black, PieceType::Rook), 59);
        board.placePiece(Piece(Color::Black, PieceType::Bishop), 63);
        Position position(board);

        assert(rules.isSquareAttacked(position, 3, Color::Black));
        assert(rules.isSquareAttacked(position, 36, Color::Black));
    }

    {
        Board board;
        board.placePiece(Piece(Color::Black, PieceType::Rook), 59);
        board.placePiece(Piece(Color::White, PieceType::Pawn), 35);
        Position position(board);

        assert(!rules.isSquareAttacked(position, 3, Color::Black));
    }

    {
        bool exceptionThrown = false;
        try {
            rules.isSquareAttacked(Position{}, 64, Color::White);
        } catch (const std::out_of_range&) {
            exceptionThrown = true;
        }
        assert(exceptionThrown);
    }
}

void testCheckDetection() {
    Rules rules;
    Board board;
    board.placePiece(Piece(Color::White, PieceType::King), 4);
    board.placePiece(Piece(Color::Black, PieceType::King), 56);
    board.placePiece(Piece(Color::Black, PieceType::Rook), 60);
    Position position(board);

    assert(rules.isInCheck(position, Color::White));
    assert(!rules.isInCheck(position, Color::Black));
}

void testAllAttacks() {
    Rules rules;
    Board board;
    board.placePiece(Piece(Color::White, PieceType::King), 4);
    board.placePiece(Piece(Color::White, PieceType::Rook), 0);
    board.placePiece(Piece(Color::Black, PieceType::King), 60);
    Position position(board);

    const std::vector<bool> whiteAttacks = rules.getAllAttacks(position, Color::White);
    const std::vector<bool> blackAttacks = rules.getAllAttacks(position, Color::Black);

    assert(whiteAttacks.size() == 64);
    assert(blackAttacks.size() == 64);
    assert(whiteAttacks[8]);
    assert(whiteAttacks[5]);
    assert(blackAttacks[52]);
    assert(!blackAttacks[8]);
}

void testPseudoLegalMoves() {
    Rules rules;

    {
        CastlingRights rights(7, 0, 63, 56);
        Position position(classicalBoard(), Color::White, rights);
        const std::vector<Move> moves = rules.generatePseudoLegalMoves(position);
        assert(moves.size() == 20);
        assert(countMovesOfType(moves, MoveType::DoublePush) == 8);
    }

    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Queen), 27);
        Position position(board);
        assert(rules.generatePseudoLegalMoves(position).size() == 27);
    }

    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 48);
        Position position(board);
        const std::vector<Move> moves = rules.generatePseudoLegalMoves(position);
        assert(moves.size() == 4);
        assert(countMovesOfType(moves, MoveType::Promotion) == 4);
        assert(containsMove(moves, Move(48, 56, MoveType::Promotion, PieceType::Queen)));
        assert(containsMove(moves, Move(48, 56, MoveType::Promotion, PieceType::Knight)));
    }

    {
        Board board;
        board.placePiece(Piece(Color::Black, PieceType::Pawn), 15);
        Position position(board, Color::Black);
        const std::vector<Move> moves = rules.generatePseudoLegalMoves(position);
        assert(moves.size() == 4);
        assert(countMovesOfType(moves, MoveType::Promotion) == 4);
    }

    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 10);
        board.placePiece(Piece(Color::Black, PieceType::Knight), 17);
        board.placePiece(Piece(Color::Black, PieceType::Bishop), 19);
        Position position(board);
        const std::vector<Move> moves = rules.generatePseudoLegalMoves(position);
        assert(containsMove(moves, Move(10, 17, MoveType::Capture)));
        assert(containsMove(moves, Move(10, 19, MoveType::Capture)));
    }
}

void testLegalMoveFiltering() {
    Rules rules;

    // Moving the pinned rook sideways would expose its king.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Rook), 12);
        board.placePiece(Piece(Color::Black, PieceType::Rook), 60);
        board.placePiece(Piece(Color::Black, PieceType::King), 56);
        Position position(board);

        const Move exposesKing(12, 13, MoveType::Basic);
        assert(containsMove(rules.generatePseudoLegalMoves(position), exposesKing));
        assert(!containsMove(rules.generateLegalMoves(position), exposesKing));
        assert(!rules.isLegalMove(position, exposesKing));
    }

    // A move that blocks the checking rook is legal; an unrelated move is not.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Bishop), 2);
        board.placePiece(Piece(Color::Black, PieceType::Rook), 60);
        board.placePiece(Piece(Color::Black, PieceType::King), 56);
        Position position(board);

        assert(rules.isInCheck(position, Color::White));
        assert(rules.isLegalMove(position, Move(2, 20, MoveType::Basic)));
        assert(!rules.isLegalMove(position, Move(2, 11, MoveType::Basic)));
    }

    // A king cannot move onto a square attacked by the opponent.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::Black, PieceType::Rook), 60);
        board.placePiece(Piece(Color::Black, PieceType::King), 56);
        Position position(board);

        assert(!rules.isLegalMove(position, Move(4, 12, MoveType::Basic)));
        assert(rules.isLegalMove(position, Move(4, 3, MoveType::Basic)));
    }

    // Geometry and MoveType are validated by membership in generated moves.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Bishop), 2);
        board.placePiece(Piece(Color::White, PieceType::Pawn), 8);
        board.placePiece(Piece(Color::Black, PieceType::King), 60);
        Position position(board);

        assert(!rules.isLegalMove(position, Move(2, 10, MoveType::Basic)));
        assert(rules.isLegalMove(position, Move(2, 11, MoveType::Basic)));
        assert(!rules.isLegalMove(position, Move(8, 24, MoveType::Basic)));
        assert(rules.isLegalMove(position, Move(8, 24, MoveType::DoublePush)));
    }
}

void testEnPassantKingSafety() {
    Rules rules;
    Board board;
    board.placePiece(Piece(Color::White, PieceType::King), 32);
    board.placePiece(Piece(Color::White, PieceType::Pawn), 33);
    board.placePiece(Piece(Color::Black, PieceType::Pawn), 50);
    board.placePiece(Piece(Color::Black, PieceType::Rook), 39);
    board.placePiece(Piece(Color::Black, PieceType::King), 56);
    Position position(board, Color::Black);

    assert(position.applyMove(Move(50, 34, MoveType::DoublePush)));
    const Move enPassant(33, 42, MoveType::EnPassant);
    assert(containsMove(rules.generatePseudoLegalMoves(position), enPassant));
    assert(!rules.isLegalMove(position, enPassant));
}

void testCastlingLegality() {
    Rules rules;

    // Classical g-side castling.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        board.placePiece(Piece(Color::Black, PieceType::King), 60);
        CastlingRights rights(7, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(rules.isLegalMove(position, Move(4, 6, MoveType::CastleToGFile)));
    }

    // A piece on the path blocks castling even if the right still exists.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Knight), 5);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        board.placePiece(Piece(Color::Black, PieceType::King), 60);
        CastlingRights rights(7, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(!containsMove(
            rules.generatePseudoLegalMoves(position),
            Move(4, 6, MoveType::CastleToGFile)
        ));
    }

    // Castling is forbidden out of check, through check, and into check.
    for (const int attackingRookSquare : {52, 61, 62}) {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        board.placePiece(Piece(Color::Black, PieceType::King), 56);
        board.placePiece(Piece(Color::Black, PieceType::Rook), attackingRookSquare);
        CastlingRights rights(7, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(!rules.isLegalMove(position, Move(4, 6, MoveType::CastleToGFile)));
    }

    // Chess960 transposition castling: king and rook exchange squares.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 5);
        board.placePiece(Piece(Color::White, PieceType::Rook), 6);
        board.placePiece(Piece(Color::Black, PieceType::King), 60);
        CastlingRights rights(6, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(rules.isLegalMove(position, Move(5, 6, MoveType::CastleToGFile)));
    }

    // Chess960 rook-only castling: the king already occupies g1.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 6);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        board.placePiece(Piece(Color::Black, PieceType::King), 60);
        CastlingRights rights(7, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(rules.isLegalMove(position, Move(6, 6, MoveType::CastleToGFile)));
    }
}

void testGameEndDetection() {
    Rules rules;

    // White is in check and has no legal move: checkmate.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 0);
        board.placePiece(Piece(Color::Black, PieceType::Queen), 9);
        board.placePiece(Piece(Color::Black, PieceType::King), 18);
        Position position(board, Color::White);

        assert(rules.isInCheck(position, Color::White));
        assert(rules.generateLegalMoves(position).empty());
        assert(rules.isCheckmate(position));
        assert(!rules.isStalemate(position));
    }

    // White is not in check but has no legal move: stalemate.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 0);
        board.placePiece(Piece(Color::Black, PieceType::King), 10);
        board.placePiece(Piece(Color::Black, PieceType::Queen), 17);
        Position position(board, Color::White);

        assert(!rules.isInCheck(position, Color::White));
        assert(rules.generateLegalMoves(position).empty());
        assert(!rules.isCheckmate(position));
        assert(rules.isStalemate(position));
    }

    // White is in check but can escape to b1, so the game is not over.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 0);
        board.placePiece(Piece(Color::Black, PieceType::Rook), 56);
        board.placePiece(Piece(Color::Black, PieceType::King), 18);
        Position position(board, Color::White);

        assert(rules.isInCheck(position, Color::White));
        assert(containsMove(
            rules.generateLegalMoves(position),
            Move(0, 1, MoveType::Basic)
        ));
        assert(!rules.isCheckmate(position));
        assert(!rules.isStalemate(position));
    }
}

int main() {
    testSquareAttacked();
    testCheckDetection();
    testAllAttacks();
    testPseudoLegalMoves();
    testLegalMoveFiltering();
    testEnPassantKingSafety();
    testCastlingLegality();
    testGameEndDetection();
    return 0;
}
