#include "Board.h"

Board::Board() : cells{} {}

std::optional<Piece> Board::getPiece(int index) const {
    return cells.at(index);
}

bool Board::placePiece(Piece p, int index) {
    if (cells.at(index).has_value()) {
        return false;
    }
    cells.at(index) = p;
    return true;
}

void Board::removePiece(int index) {
    cells.at(index).reset();
}

bool Board::movePiece(int from, int to) {
    std::optional<Piece>& source = cells.at(from);
    std::optional<Piece>& destination = cells.at(to);

    if (!source.has_value()) {
        return false;
    }
    if (from == to) {
        return false;
    }
    destination = source;
    source.reset();
    return true;
}