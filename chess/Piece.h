#ifndef CHESS_ENGINE_PIECE_H
#define CHESS_ENGINE_PIECE_H

enum class PieceType {
    Pawn,
    Knight,
    Bishop,
    Rook,
    Queen,
    King
};

enum class Color {
    White,
    Black
};

class Piece {
private:
    Color color;
    PieceType type;

public:
    Piece(Color c, PieceType pt);
    Color getColor() const;
    PieceType getType() const;

};


#endif //CHESS_ENGINE_PIECE_H
