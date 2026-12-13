#include <cassert>
#include <optional>
#include "Board.h"

void testBoard() {
    Board b;
    for (int i = 0; i < 64; ++i) {
        assert(!b.getPiece(i).has_value());
    }
}

void testPlacePiece() {
    Board b;
    int index[5] = {0, 5, 7, 63, 63};
    bool result[5] = {true, true, true, true, false};
    for (int i = 0; i < 5; ++i) {
        assert(b.placePiece(Piece(Color::White, PieceType::Pawn), index[i]) == result[i]);
    }

    bool exceptionThrown = false;
    try {
        b.placePiece(Piece(Color::White, PieceType::Pawn), 100);
    } catch (const std::out_of_range&) {
        exceptionThrown = true;
    }
    assert(exceptionThrown);
}

void testRemovePiece() {
    Board b;
    int index[5] = {0, 5, 7, 62, 63};
    for (int i = 0; i < 4; ++i) { // last index is testing removing element from empty cell
        assert(b.placePiece(Piece(Color::White, PieceType::Pawn), index[i]) == true);
    }

    for (int i = 0; i < 4; ++i) {
        assert(b.getPiece(index[i]).has_value());
    }
    for (int i = 0; i < 5; ++i) {
        b.removePiece(index[i]);
        assert(!b.getPiece(index[i]).has_value());
    }

    bool exceptionThrown = false;
    try {
        b.removePiece(100);
    } catch (const std::out_of_range&) {
        exceptionThrown = true;
    }
    assert(exceptionThrown);
}

void testMovePiece() {
    Board b;
    b.placePiece(Piece(Color::Black, PieceType::Pawn), 0);
    b.placePiece(Piece(Color::Black, PieceType::Pawn), 2);
    b.placePiece(Piece(Color::Black, PieceType::Pawn), 3);

    assert(b.movePiece(0, 0) == false);
    assert(b.movePiece(1, 2) == false);
    assert(b.movePiece(0, 3) == true);
    assert(b.movePiece(3, 4) == true);
    assert(!b.getPiece(0).has_value());
    assert(!b.getPiece(3).has_value());
    assert(b.getPiece(4).has_value());
    assert(b.getPiece(4)->getColor() == Color::Black);
    assert(b.getPiece(4)->getType() == PieceType::Pawn);
    assert(b.getPiece(2).has_value());

    int exceptions = 0;
    try {
        b.movePiece(4, 100);
    } catch (const std::out_of_range&) {
        ++exceptions;
    }
    try {
        b.movePiece(100, 4);
    } catch (const std::out_of_range&) {
        ++exceptions;
    }
    try {
        b.movePiece(100, 101);
    } catch (const std::out_of_range&) {
        ++exceptions;
    }
    try {
        b.movePiece(100, 100);
    } catch (const std::out_of_range&) {
        ++exceptions;
    }
    assert(exceptions == 4);
}

void testGetPiece() {
    Board b;
    b.placePiece(Piece(Color::Black, PieceType::Pawn), 0);
    b.placePiece(Piece(Color::White, PieceType::Bishop), 1);

    assert(b.getPiece(0).has_value());
    assert(b.getPiece(1).has_value());
    assert(b.getPiece(0).value().getColor() == Color::Black);
    assert(b.getPiece(0).value().getType() == PieceType::Pawn);

    bool exception = false;
    try {
        b.getPiece(100);
    } catch (const std::out_of_range&) {
        exception = true;
    }
    assert(exception == true);
}

int main() {
    testBoard();
    testGetPiece();
    testMovePiece();
    testPlacePiece();
    testRemovePiece();

    return 0;
}