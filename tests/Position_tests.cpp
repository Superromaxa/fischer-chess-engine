#include <cassert>
#include <stdexcept>
#include "Board.h"
#include "Position.h"

namespace {
void assertEmpty(const Position& position, int index) {
    assert(!position.getBoard().getPiece(index).has_value());
}

void assertPiece(const Position& position, int index, Color color, PieceType type) {
    const std::optional<Piece> piece = position.getBoard().getPiece(index);
    assert(piece.has_value());
    assert(piece->getColor() == color);
    assert(piece->getType() == type);
}
}

void testConstructor() {
    Position p;
    for (int i = 0; i < 64; ++i) {
        assert(!p.getBoard().getPiece(i).has_value());
    }

    Board b;
    b.placePiece(Piece{Color::White, PieceType::Bishop}, 1);
    b.placePiece(Piece{Color::Black, PieceType::King}, 2);
    Position p2 = Position(b, Color::Black);
    assert(p2.getBoard().getPiece(1).value().getType() == PieceType::Bishop);
    assert(p2.getBoard().getPiece(1).value().getColor() == Color::White);
    assert(p2.getBoard().getPiece(2).value().getType() == PieceType::King);
    assert(p2.getBoard().getPiece(2).value().getColor() == Color::Black);
    assert(p2.getMoveSide() == Color::Black);
}

void testWrong() {
    {
        Position position;
        assert(!position.applyMove(Move(0, 1, MoveType::Basic)));
    }

    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Knight), 0);
        Position position(board);
        assert(!position.applyMove(Move(0, 0, MoveType::Basic)));
        assertPiece(position, 0, Color::White, PieceType::Knight);
    }

    {
        Board board;
        board.placePiece(Piece(Color::Black, PieceType::Knight), 0);
        Position position(board, Color::White);
        assert(!position.applyMove(Move(0, 1, MoveType::Basic)));
        assertPiece(position, 0, Color::Black, PieceType::Knight);
    }

    {
        Position position;
        bool exceptionThrown = false;
        try {
            position.applyMove(Move(-1, 0, MoveType::Basic));
        } catch (const std::out_of_range&) {
            exceptionThrown = true;
        }
        assert(exceptionThrown);
    }

    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Knight), 0);
        Position position(board);
        bool exceptionThrown = false;
        try {
            position.applyMove(Move(0, 1, static_cast<MoveType>(100)));
        } catch (const std::logic_error&) {
            exceptionThrown = true;
        }
        assert(exceptionThrown);
    }

}

void testBasic() {
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Knight), 1);
        board.placePiece(Piece(Color::Black, PieceType::Bishop), 62);
        Position position(board);

        assert(position.applyMove(Move(1, 18, MoveType::Basic)));
        assertEmpty(position, 1);
        assertPiece(position, 18, Color::White, PieceType::Knight);
        assert(position.getMoveSide() == Color::Black);
        assert(position.getHalfMoveClock() == 1);
        assert(position.getFullMoveNumber() == 1);

        assert(position.applyMove(Move(62, 45, MoveType::Basic)));
        assertEmpty(position, 62);
        assertPiece(position, 45, Color::Black, PieceType::Bishop);
        assert(position.getMoveSide() == Color::White);
        assert(position.getHalfMoveClock() == 2);
        assert(position.getFullMoveNumber() == 2);
    }

    // Both cells are empty.
    {
        Position position;
        assert(!position.applyMove(Move(10, 18, MoveType::Basic)));
    }

    // The source is empty and the destination is occupied.
    {
        Board board;
        board.placePiece(Piece(Color::Black, PieceType::Bishop), 18);
        Position position(board);
        assert(!position.applyMove(Move(10, 18, MoveType::Basic)));
        assertPiece(position, 18, Color::Black, PieceType::Bishop);
    }

    // Basic cannot move to an occupied destination.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Knight), 10);
        board.placePiece(Piece(Color::Black, PieceType::Bishop), 18);
        Position position(board);
        assert(!position.applyMove(Move(10, 18, MoveType::Basic)));
        assertPiece(position, 10, Color::White, PieceType::Knight);
        assertPiece(position, 18, Color::Black, PieceType::Bishop);
    }
}

void testCapture() {
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Knight), 1);
        board.placePiece(Piece(Color::Black, PieceType::Bishop), 18);
        Position position(board);

        assert(position.applyMove(Move(1, 18, MoveType::Capture)));
        assertEmpty(position, 1);
        assertPiece(position, 18, Color::White, PieceType::Knight);
        assert(position.getMoveSide() == Color::Black);
        assert(position.getHalfMoveClock() == 0);
    }

    // Both cells are empty.
    {
        Position position;
        assert(!position.applyMove(Move(1, 18, MoveType::Capture)));
    }

    // The source is empty and the destination is occupied.
    {
        Board board;
        board.placePiece(Piece(Color::Black, PieceType::Bishop), 18);
        Position position(board);
        assert(!position.applyMove(Move(1, 18, MoveType::Capture)));
        assertPiece(position, 18, Color::Black, PieceType::Bishop);
    }

    // The source is occupied and the destination is empty.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Knight), 1);
        Position position(board);
        assert(!position.applyMove(Move(1, 18, MoveType::Capture)));
        assertPiece(position, 1, Color::White, PieceType::Knight);
        assertEmpty(position, 18);
    }

    // A piece cannot capture a piece of the same color.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Knight), 1);
        board.placePiece(Piece(Color::White, PieceType::Bishop), 18);
        Position position(board);
        assert(!position.applyMove(Move(1, 18, MoveType::Capture)));
        assertPiece(position, 1, Color::White, PieceType::Knight);
        assertPiece(position, 18, Color::White, PieceType::Bishop);
    }

}

void testDoublePush() {
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 12);
        board.placePiece(Piece(Color::Black, PieceType::Pawn), 51);
        Position position(board);

        assert(position.applyMove(Move(12, 28, MoveType::DoublePush)));
        assertEmpty(position, 12);
        assertPiece(position, 28, Color::White, PieceType::Pawn);
        assert(position.getEnPassant().has_value());
        assert(*position.getEnPassant() == 20);
        assert(position.getHalfMoveClock() == 0);

        assert(position.applyMove(Move(51, 35, MoveType::DoublePush)));
        assertEmpty(position, 51);
        assertPiece(position, 35, Color::Black, PieceType::Pawn);
        assert(position.getEnPassant().has_value());
        assert(*position.getEnPassant() == 43);
        assert(position.getFullMoveNumber() == 2);
    }

    // Only a pawn on its starting rank can make a double push.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Knight), 12);
        Position position(board);
        assert(!position.applyMove(Move(12, 28, MoveType::DoublePush)));
    }

    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 20);
        Position position(board);
        assert(!position.applyMove(Move(20, 36, MoveType::DoublePush)));
    }

    // The intermediate cell must be empty.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 12);
        board.placePiece(Piece(Color::Black, PieceType::Knight), 20);
        Position position(board);
        assert(!position.applyMove(Move(12, 28, MoveType::DoublePush)));
        assertPiece(position, 12, Color::White, PieceType::Pawn);
    }

}

void testEnPassant() {
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 12); // e2
        board.placePiece(Piece(Color::Black, PieceType::Pawn), 27); // d4
        Position position(board);

        assert(position.applyMove(Move(12, 28, MoveType::DoublePush))); // e2-e4
        assert(position.applyMove(Move(27, 20, MoveType::EnPassant)));  // d4xe3
        assertEmpty(position, 27);
        assertEmpty(position, 28);
        assertPiece(position, 20, Color::Black, PieceType::Pawn);
        assert(!position.getEnPassant().has_value());
        assert(position.getHalfMoveClock() == 0);
        assert(position.getFullMoveNumber() == 2);
    }

    // En passant is impossible when the position has no en passant target.
    {
        Board board;
        board.placePiece(Piece(Color::Black, PieceType::Pawn), 27);
        board.placePiece(Piece(Color::White, PieceType::Pawn), 28);
        Position position(board, Color::Black);
        assert(!position.applyMove(Move(27, 20, MoveType::EnPassant)));
        assertPiece(position, 27, Color::Black, PieceType::Pawn);
        assertPiece(position, 28, Color::White, PieceType::Pawn);
    }

    // A pawn on h4 cannot wrap around the board and capture on a3.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 8);  // a2
        board.placePiece(Piece(Color::Black, PieceType::Pawn), 31); // h4
        Position position(board);

        assert(position.applyMove(Move(8, 24, MoveType::DoublePush))); // a2-a4
        assert(!position.applyMove(Move(31, 16, MoveType::EnPassant)));
        assertPiece(position, 31, Color::Black, PieceType::Pawn);
        assertPiece(position, 24, Color::White, PieceType::Pawn);
    }

}

void testPromotion() {
    // A white pawn promotes from the seventh to the eighth rank.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 48);
        Position position(board);

        assert(position.applyMove(Move(48, 56, MoveType::Promotion, PieceType::Queen)));
        assertEmpty(position, 48);
        assertPiece(position, 56, Color::White, PieceType::Queen);
    }

    // A black pawn promotes from the second to the first rank.
    {
        Board board;
        board.placePiece(Piece(Color::Black, PieceType::Pawn), 15);
        Position position(board, Color::Black);

        assert(position.applyMove(Move(15, 7, MoveType::Promotion, PieceType::Knight)));
        assertEmpty(position, 15);
        assertPiece(position, 7, Color::Black, PieceType::Knight);
        assert(position.getFullMoveNumber() == 2);
    }

    // A pawn outside the seventh/second rank cannot promote.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 40);
        Position position(board);
        assert(!position.applyMove(Move(40, 48, MoveType::Promotion, PieceType::Queen)));
        assertPiece(position, 40, Color::White, PieceType::Pawn);
    }

    {
        Board board;
        board.placePiece(Piece(Color::Black, PieceType::Pawn), 23);
        Position position(board, Color::Black);
        assert(!position.applyMove(Move(23, 15, MoveType::Promotion, PieceType::Queen)));
        assertPiece(position, 23, Color::Black, PieceType::Pawn);
    }

    // Promotion requires a target piece type, and King/Pawn are forbidden.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 48);
        Position position(board);
        assert(!position.applyMove(Move(48, 56, MoveType::Promotion)));
        assert(!position.applyMove(Move(48, 56, MoveType::Promotion, PieceType::King)));
        assertPiece(position, 48, Color::White, PieceType::Pawn);
    }

}

void testPromotionCapture() {
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 54); // g7
        board.placePiece(Piece(Color::Black, PieceType::Rook), 63); // h8
        Position position(board);

        assert(position.applyMove(Move(54, 63, MoveType::PromotionCapture, PieceType::Queen)));
        assertEmpty(position, 54);
        assertPiece(position, 63, Color::White, PieceType::Queen);
        assert(position.getHalfMoveClock() == 0);
    }

    {
        Board board;
        board.placePiece(Piece(Color::Black, PieceType::Pawn), 9); // b2
        board.placePiece(Piece(Color::White, PieceType::Rook), 0); // a1
        Position position(board, Color::Black);

        assert(position.applyMove(Move(9, 0, MoveType::PromotionCapture, PieceType::Bishop)));
        assertEmpty(position, 9);
        assertPiece(position, 0, Color::Black, PieceType::Bishop);
    }

    // The destination must contain an opponent's piece.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 54);
        Position position(board);
        assert(!position.applyMove(Move(54, 63, MoveType::PromotionCapture, PieceType::Queen)));
        assertPiece(position, 54, Color::White, PieceType::Pawn);
        assertEmpty(position, 63);
    }

    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Pawn), 54);
        board.placePiece(Piece(Color::White, PieceType::Rook), 63);
        Position position(board);
        assert(!position.applyMove(Move(54, 63, MoveType::PromotionCapture, PieceType::Queen)));
        assertPiece(position, 54, Color::White, PieceType::Pawn);
        assertPiece(position, 63, Color::White, PieceType::Rook);
    }

}

void testCastling() {
    // Classical white castling to the g-file.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        CastlingRights rights(7, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(position.applyMove(Move(4, 6, MoveType::CastleToGFile)));
        assertEmpty(position, 4);
        assertEmpty(position, 7);
        assertPiece(position, 6, Color::White, PieceType::King);
        assertPiece(position, 5, Color::White, PieceType::Rook);
        assert(!position.getCastlingRights().hasRight(Color::White, CastleSide::GFile));
        assert(!position.getCastlingRights().hasRight(Color::White, CastleSide::CFile));
        assert(position.getMoveSide() == Color::Black);
        assert(position.getHalfMoveClock() == 1);
    }

    // Classical black castling to the c-file.
    {
        Board board;
        board.placePiece(Piece(Color::Black, PieceType::King), 60);
        board.placePiece(Piece(Color::Black, PieceType::Rook), 56);
        CastlingRights rights(std::nullopt, std::nullopt, std::nullopt, 56);
        Position position(board, Color::Black, rights);

        assert(position.applyMove(Move(60, 58, MoveType::CastleToCFile)));
        assertEmpty(position, 60);
        assertEmpty(position, 56);
        assertPiece(position, 58, Color::Black, PieceType::King);
        assertPiece(position, 59, Color::Black, PieceType::Rook);
        assert(position.getMoveSide() == Color::White);
        assert(position.getFullMoveNumber() == 2);
    }

    // Chess960: king and rook exchange their starting squares.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 5);
        board.placePiece(Piece(Color::White, PieceType::Rook), 6);
        CastlingRights rights(6, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(position.applyMove(Move(5, 6, MoveType::CastleToGFile)));
        assertPiece(position, 6, Color::White, PieceType::King);
        assertPiece(position, 5, Color::White, PieceType::Rook);
    }

    // Chess960: the king is already on its final square, so only the rook moves.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 6);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        CastlingRights rights(7, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(position.applyMove(Move(6, 6, MoveType::CastleToGFile)));
        assertPiece(position, 6, Color::White, PieceType::King);
        assertPiece(position, 5, Color::White, PieceType::Rook);
        assertEmpty(position, 7);
    }

    // Chess960: the rook is already on its final square, so only the king moves.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Rook), 5);
        CastlingRights rights(5, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(position.applyMove(Move(4, 6, MoveType::CastleToGFile)));
        assertEmpty(position, 4);
        assertPiece(position, 6, Color::White, PieceType::King);
        assertPiece(position, 5, Color::White, PieceType::Rook);
    }

    // Chess960 c-side: king and rook exchange their starting squares.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 3);
        board.placePiece(Piece(Color::White, PieceType::Rook), 2);
        CastlingRights rights(std::nullopt, 2, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(position.applyMove(Move(3, 2, MoveType::CastleToCFile)));
        assertPiece(position, 2, Color::White, PieceType::King);
        assertPiece(position, 3, Color::White, PieceType::Rook);
    }

    // A right without the corresponding rook is rejected without changing the board.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        CastlingRights rights(7, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(!position.applyMove(Move(4, 6, MoveType::CastleToGFile)));
        assertPiece(position, 4, Color::White, PieceType::King);
        assertEmpty(position, 6);
    }

    // An unrelated piece on a destination square blocks application of castling.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        board.placePiece(Piece(Color::White, PieceType::Knight), 5);
        CastlingRights rights(7, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(!position.applyMove(Move(4, 6, MoveType::CastleToGFile)));
        assertPiece(position, 4, Color::White, PieceType::King);
        assertPiece(position, 7, Color::White, PieceType::Rook);
        assertPiece(position, 5, Color::White, PieceType::Knight);
    }

    // Castling without the corresponding right is rejected.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        Position position(board);

        assert(!position.applyMove(Move(4, 6, MoveType::CastleToGFile)));
        assertPiece(position, 4, Color::White, PieceType::King);
        assertPiece(position, 7, Color::White, PieceType::Rook);
    }

    // The destination must match the color and castling side.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        CastlingRights rights(7, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(!position.applyMove(Move(4, 62, MoveType::CastleToGFile)));
        assertPiece(position, 4, Color::White, PieceType::King);
        assertPiece(position, 7, Color::White, PieceType::Rook);
        assert(position.getCastlingRights().hasRight(Color::White, CastleSide::GFile));
    }

    // Castling cannot contain a promotion type.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        CastlingRights rights(7, std::nullopt, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(!position.applyMove(Move(4, 6, MoveType::CastleToGFile, PieceType::Queen)));
        assertPiece(position, 4, Color::White, PieceType::King);
        assertPiece(position, 7, Color::White, PieceType::Rook);
    }
}

void testCastlingRightsUpdates() {
    // Moving the registered g-side rook revokes only its own right.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        board.placePiece(Piece(Color::White, PieceType::Rook), 0);
        CastlingRights rights(7, 0, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(position.applyMove(Move(7, 15, MoveType::Basic)));
        assert(!position.getCastlingRights().hasRight(Color::White, CastleSide::GFile));
        assert(position.getCastlingRights().hasRight(Color::White, CastleSide::CFile));
    }

    // Moving an unregistered rook does not affect either right.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        board.placePiece(Piece(Color::White, PieceType::Rook), 0);
        board.placePiece(Piece(Color::White, PieceType::Rook), 3);
        CastlingRights rights(7, 0, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(position.applyMove(Move(3, 11, MoveType::Basic)));
        assert(position.getCastlingRights().hasRight(Color::White, CastleSide::GFile));
        assert(position.getCastlingRights().hasRight(Color::White, CastleSide::CFile));
    }

    // Any successful king move revokes both rights.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::King), 4);
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        board.placePiece(Piece(Color::White, PieceType::Rook), 0);
        CastlingRights rights(7, 0, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(position.applyMove(Move(4, 12, MoveType::Basic)));
        assert(!position.getCastlingRights().hasRight(Color::White, CastleSide::GFile));
        assert(!position.getCastlingRights().hasRight(Color::White, CastleSide::CFile));
    }

    // Capturing a registered rook revokes the captured side's matching right.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Bishop), 55);
        board.placePiece(Piece(Color::Black, PieceType::King), 60);
        board.placePiece(Piece(Color::Black, PieceType::Rook), 63);
        board.placePiece(Piece(Color::Black, PieceType::Rook), 56);
        CastlingRights rights(std::nullopt, std::nullopt, 63, 56);
        Position position(board, Color::White, rights);

        assert(position.applyMove(Move(55, 63, MoveType::Capture)));
        assert(!position.getCastlingRights().hasRight(Color::Black, CastleSide::GFile));
        assert(position.getCastlingRights().hasRight(Color::Black, CastleSide::CFile));
    }

    // A rejected move must leave all rights unchanged.
    {
        Board board;
        board.placePiece(Piece(Color::White, PieceType::Rook), 7);
        board.placePiece(Piece(Color::Black, PieceType::Knight), 15);
        CastlingRights rights(7, 0, std::nullopt, std::nullopt);
        Position position(board, Color::White, rights);

        assert(!position.applyMove(Move(7, 15, MoveType::Basic)));
        assert(position.getCastlingRights().hasRight(Color::White, CastleSide::GFile));
        assert(position.getCastlingRights().hasRight(Color::White, CastleSide::CFile));
    }
}

void testApplyMove() {
    testWrong();
    testBasic();
    testCapture();
    testDoublePush();
    testEnPassant();
    testPromotion();
    testPromotionCapture();
    testCastling();
    testCastlingRightsUpdates();
}

int main() {
    testConstructor();
    testApplyMove();
    return 0;
}
