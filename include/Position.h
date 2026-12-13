#ifndef CHESS_ENGINE_POSITION_H
#define CHESS_ENGINE_POSITION_H

#include <optional>
#include "Board.h"
#include "Move.h"

enum class CastleSide {
    GFile,
    CFile
};

class CastlingRights {
private:
    std::optional<int> whiteGSideRook;
    std::optional<int> whiteCSideRook;
    std::optional<int> blackGSideRook;
    std::optional<int> blackCSideRook;

public:
    CastlingRights();

    CastlingRights(
        std::optional<int> whiteGSideRook,
        std::optional<int> whiteCSideRook,
        std::optional<int> blackGSideRook,
        std::optional<int> blackCSideRook
    );

    bool hasRight(Color color, CastleSide castleSide) const;
    std::optional<int> getRookSquare(Color color, CastleSide castleSide) const;
    void revoke(Color color, CastleSide castleSide);
    void revokeAll(Color color);
};

class Position {
private:
    Board board;
    Color moveSide = Color::White;
    std::optional<int> enPassant;
    CastlingRights castlingRights;
    int halfmoveClock = 0;
    int fullmoveNumber = 1;
    std::optional<int> whiteKingSquare;
    std::optional<int> blackKingSquare;

public:
    Position();
    Position(
        const Board& board,
        Color moveSide = Color::White,
        CastlingRights castlingRights = CastlingRights{},
        int halfmoveClock = 0,
        int fullmoveNumber = 1
    );
    const Board& getBoard() const;
    Color getMoveSide() const;
    std::optional<int> getEnPassant() const;
    int getHalfMoveClock() const;
    int getFullMoveNumber() const;
    const CastlingRights& getCastlingRights() const;
    bool applyMove(const Move& move);
    std::optional<int> getKingSquare(Color c) const;
};


#endif //CHESS_ENGINE_POSITION_H
