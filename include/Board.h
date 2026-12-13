#ifndef CHESS_ENGINE_BOARD_H
#define CHESS_ENGINE_BOARD_H

#include <array>
#include <optional>
#include "Piece.h"

class Board {
private:
    std::array<std::optional<Piece>, 64> cells;

public:
    Board();
    std::optional<Piece> getPiece(int index) const;
    bool placePiece(Piece, int);
    void removePiece(int index);
    bool movePiece(int from, int to);
};


#endif //CHESS_ENGINE_BOARD_H
