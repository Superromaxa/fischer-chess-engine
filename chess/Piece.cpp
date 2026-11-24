#include "Piece.h"

Piece::Piece(Color c, PieceType pt): color(c), type(pt) {}

Color Piece::getColor() const {
    return color;
}

PieceType Piece::getType() const {
    return type;
}