#include <cassert>
#include <vector>
#include "Game.h"

namespace {
bool containsMove(const std::vector<Move>& moves, const Move& expected) {
    for (const Move& move : moves) {
        if (move == expected) {
            return true;
        }
    }
    return false;
}

Board boardWithKings(int whiteKing = 4, int blackKing = 60) {
    Board board;
    assert(board.placePiece(Piece(Color::White, PieceType::King), whiteKing));
    assert(board.placePiece(Piece(Color::Black, PieceType::King), blackKing));
    return board;
}
}

void testClassicalGame() {
    Game game;

    assert(game.getResult() == GameStatus::Ongoing);
    assert(game.getMoveHistory().empty());
    assert(game.getLegalMoves().size() == 20);

    const auto whiteKing = game.getPosition().getBoard().getPiece(4);
    const auto blackQueen = game.getPosition().getBoard().getPiece(59);
    assert(whiteKing.has_value());
    assert(whiteKing->getColor() == Color::White);
    assert(whiteKing->getType() == PieceType::King);
    assert(blackQueen.has_value());
    assert(blackQueen->getColor() == Color::Black);
    assert(blackQueen->getType() == PieceType::Queen);
}

void testMoveValidationAndHistory() {
    Game game;
    const Move illegalMove(12, 28, MoveType::Basic);
    assert(!game.makeMove(illegalMove));
    assert(game.getMoveHistory().empty());
    assert(game.getPosition().getMoveSide() == Color::White);

    const Move e2e4(12, 28, MoveType::DoublePush);
    assert(containsMove(game.getLegalMoves(), e2e4));
    assert(game.makeMove(e2e4));
    assert(game.getMoveHistory().size() == 1);
    assert(game.getMoveHistory().front() == e2e4);
    assert(game.getPosition().getMoveSide() == Color::Black);
    assert(game.getResult() == GameStatus::Ongoing);
}

void testTerminalPositions() {
    {
        Board board = boardWithKings(0, 18);
        assert(board.placePiece(Piece(Color::Black, PieceType::Queen), 9));
        Game game(Position(board, Color::White));

        assert(game.getResult() == GameStatus::BlackWon);
        assert(game.getLegalMoves().empty());
        assert(!game.makeMove(Move(0, 1, MoveType::Basic)));
    }

    {
        Board board = boardWithKings(45, 63);
        assert(board.placePiece(Piece(Color::White, PieceType::Queen), 54));
        Game game(Position(board, Color::Black));

        assert(game.getResult() == GameStatus::WhiteWon);
    }

    {
        Board board = boardWithKings(0, 10);
        assert(board.placePiece(Piece(Color::Black, PieceType::Queen), 17));
        Game game(Position(board, Color::White));

        assert(game.getResult() == GameStatus::DrawByStalemate);
        assert(game.getLegalMoves().empty());
    }

    {
        Board board;
        assert(board.placePiece(Piece(Color::White, PieceType::King), 4));
        Game game{Position(board)};

        assert(game.getResult() == GameStatus::Invalid);
        assert(game.getLegalMoves().empty());
    }
}

void testThreefoldRepetition() {
    Board board = boardWithKings();
    assert(board.placePiece(Piece(Color::White, PieceType::Knight), 1));
    assert(board.placePiece(Piece(Color::Black, PieceType::Knight), 57));
    Game game{Position(board)};

    const Move cycle[] = {
        Move(1, 18, MoveType::Basic),
        Move(57, 42, MoveType::Basic),
        Move(18, 1, MoveType::Basic),
        Move(42, 57, MoveType::Basic)
    };

    for (int repetition = 0; repetition < 2; ++repetition) {
        for (const Move& move : cycle) {
            assert(game.makeMove(move));
        }
        assert(game.getResult() ==
               (repetition == 0 ? GameStatus::Ongoing : GameStatus::DrawByRepetition));
    }

    assert(game.getMoveHistory().size() == 8);
    assert(game.getLegalMoves().empty());
}

void testFiftyMoveRule() {
    Board board = boardWithKings();
    assert(board.placePiece(Piece(Color::White, PieceType::Rook), 0));
    assert(board.placePiece(Piece(Color::Black, PieceType::Rook), 63));
    Game game(Position(board, Color::White, CastlingRights{}, 99));

    assert(game.getResult() == GameStatus::Ongoing);
    assert(game.makeMove(Move(0, 8, MoveType::Basic)));
    assert(game.getPosition().getHalfMoveClock() == 100);
    assert(game.getResult() == GameStatus::DrawByFiftyMoveRule);
}

void testInsufficientMaterial() {
    {
        Game game{Position(boardWithKings())};
        assert(game.getResult() == GameStatus::DrawByInsufficientMaterial);
    }

    {
        Board board = boardWithKings();
        assert(board.placePiece(Piece(Color::White, PieceType::Knight), 1));
        Game game{Position(board)};
        assert(game.getResult() == GameStatus::DrawByInsufficientMaterial);
    }

    {
        Board board = boardWithKings();
        assert(board.placePiece(Piece(Color::White, PieceType::Bishop), 2));
        assert(board.placePiece(Piece(Color::Black, PieceType::Bishop), 47));
        Game game{Position(board)};
        assert(game.getResult() == GameStatus::DrawByInsufficientMaterial);
    }

    {
        Board board = boardWithKings();
        assert(board.placePiece(Piece(Color::White, PieceType::Bishop), 2));
        assert(board.placePiece(Piece(Color::Black, PieceType::Bishop), 46));
        Game game{Position(board)};
        assert(game.getResult() == GameStatus::Ongoing);
    }
}

int main() {
    testClassicalGame();
    testMoveValidationAndHistory();
    testTerminalPositions();
    testThreefoldRepetition();
    testFiftyMoveRule();
    testInsufficientMaterial();
    return 0;
}
