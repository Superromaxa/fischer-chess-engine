#include "Rules.h"
#include <optional>
#include <stdexcept>
#include <utility>

namespace {
    enum class RayCheck {
        Continue,
        Attacked,
        Blocked
    };

    RayCheck checkRaySquare(const Position& position, Color attackerColor, int attackerIndex, bool diagCheck) {
        std::optional<Piece> pc = position.getBoard().getPiece(attackerIndex);
        if (!pc.has_value()) {
            return RayCheck::Continue;
        }
        Piece piece = pc.value();
        if (diagCheck) {
            if ((piece.getType() == PieceType::Queen || piece.getType() == PieceType::Bishop)
                && piece.getColor() == attackerColor) {
                return RayCheck::Attacked;
                }
            return RayCheck::Blocked;
        }
        if ((piece.getType() == PieceType::Queen || piece.getType() == PieceType::Rook)
                && piece.getColor() == attackerColor) {
            return RayCheck::Attacked;
                }
        return RayCheck::Blocked;

    }
};

namespace {
    struct CastlingInfo {
        int kingFrom;
        int kingTo;
        int rookFrom;
        int rookTo;
    };

    std::optional<CastlingInfo> getCastlingInfo(const Position& position, const Move& move) {
        CastleSide side;
        if (move.getMoveType() == MoveType::CastleToGFile) {
            side = CastleSide::GFile;
        } else if (move.getMoveType() == MoveType::CastleToCFile) {
            side = CastleSide::CFile;
        } else {
            return std::nullopt;
        }

        if (move.getPromotionType().has_value()) {
            return std::nullopt;
        }

        const Color moveSide = position.getMoveSide();
        const int rankOffset = moveSide == Color::White ? 0 : 56;
        const int kingFrom = move.getFrom();
        const int kingTo = rankOffset + (side == CastleSide::GFile ? 6 : 2);
        const int rookTo = rankOffset + (side == CastleSide::GFile ? 5 : 3);

        if (move.getTo() != kingTo || kingFrom < rankOffset || kingFrom > rankOffset + 7) {
            return std::nullopt;
        }

        const std::optional<Piece> king = position.getBoard().getPiece(kingFrom);
        if (!king.has_value() || king->getType() != PieceType::King || king->getColor() != moveSide) {
            return std::nullopt;
        }

        const std::optional<int> rookFrom = position.getCastlingRights().getRookSquare(moveSide, side);
        if (!rookFrom.has_value() || *rookFrom < rankOffset || *rookFrom > rankOffset + 7) {
            return std::nullopt;
        }
        if ((side == CastleSide::GFile && *rookFrom <= kingFrom) ||
            (side == CastleSide::CFile && *rookFrom >= kingFrom)) {
            return std::nullopt;
        }

        const std::optional<Piece> rook = position.getBoard().getPiece(*rookFrom);
        if (!rook.has_value() || rook->getType() != PieceType::Rook || rook->getColor() != moveSide) {
            return std::nullopt;
        }

        auto pathIsClear = [&](int from, int to) {
            if (from == to) {
                return true;
            }

            const int step = to > from ? 1 : -1;
            for (int square = from + step;; square += step) {
                if (square != kingFrom && square != *rookFrom &&
                    position.getBoard().getPiece(square).has_value()) {
                    return false;
                }
                if (square == to) {
                    break;
                }
            }
            return true;
        };

        if (!pathIsClear(kingFrom, kingTo) || !pathIsClear(*rookFrom, rookTo)) {
            return std::nullopt;
        }

        return CastlingInfo{kingFrom, kingTo, *rookFrom, rookTo};
    }

    void addRows(std::vector<Move>& moves, const Position& position, int index, Color moveSide, bool isDiagonal) {
        static constexpr std::pair<int, int> diagonalDirections[] = {
            {-1, -1}, {-1, 1}, {1, -1}, {1, 1}
        };
        static constexpr std::pair<int, int> straightDirections[] = {
            {-1, 0}, {1, 0}, {0, -1}, {0, 1}
        };

        const std::pair<int, int>* directions =
            isDiagonal ? diagonalDirections : straightDirections;
        const int startLine = index / 8;
        const int startColumn = index % 8;

        for (int direction = 0; direction < 4; ++direction) {
            const auto [di, dj] = directions[direction];
            int line = startLine + di;
            int column = startColumn + dj;

            while (line >= 0 && line < 8 && column >= 0 && column < 8) {
                const int destination = line * 8 + column;
                const std::optional<Piece> target = position.getBoard().getPiece(destination);

                if (!target.has_value()) {
                    moves.emplace_back(index, destination, MoveType::Basic);
                } else {
                    if (target->getColor() != moveSide && target->getType() != PieceType::King) {
                        moves.emplace_back(index, destination, MoveType::Capture);
                    }
                    break;
                }

                line += di;
                column += dj;
            }
        }
    }

    void addMoves(std::vector<Move>& moves, const Position& position, int index, Color moveSide) {
        const int i = index / 8;
        const int j = index % 8;
        const Piece movingPiece = position.getBoard().getPiece(index).value();
        const PieceType pt = movingPiece.getType();

        switch (pt) {
            case PieceType::Knight: {
                const std::pair<int, int> knightPositions[] =
                    {{1, 2}, {-1, 2}, {1, -2}, {-1, -2},{2, 1}, {-2, 1}, {2, -1}, {-2, -1}};
                for (auto [di, dj] : knightPositions) {
                    if (0 <= i + di && i + di < 8 && 0 <= j + dj && j + dj < 8) {
                        const std::optional<Piece> attackedPiece =
                            position.getBoard().getPiece((i + di) * 8 + j + dj);
                        if (!attackedPiece.has_value()) {
                            moves.emplace_back(index, (i + di) * 8 + j + dj, MoveType::Basic);
                        } else if (attackedPiece->getColor() != moveSide &&
                                   attackedPiece->getType() != PieceType::King) {
                            moves.emplace_back(index, (i + di) * 8 + j + dj, MoveType::Capture);
                        }
                    }
                }
                break;
            }

            case PieceType::King: {
                const std::pair<int, int> kingPositions[] =
                    {{1, 0}, {-1, 0}, {0, -1}, {0, 1}, {1, -1}, {-1, -1},{1, 1}, {-1, 1}};
                for (auto [di, dj] : kingPositions) {
                    if (0 <= i + di && i + di < 8 && 0 <= j + dj && j + dj < 8) {
                        const std::optional<Piece> attackedPiece =
                            position.getBoard().getPiece((i + di) * 8 + j + dj);
                        if (!attackedPiece.has_value()) {
                            moves.emplace_back(index, (i + di) * 8 + j + dj, MoveType::Basic);
                        } else if (attackedPiece->getColor() != moveSide &&
                                   attackedPiece->getType() != PieceType::King) {
                            moves.emplace_back(index, (i + di) * 8 + j + dj, MoveType::Capture);
                        }
                    }
                }
                if (position.getCastlingRights().hasRight(moveSide, CastleSide::CFile)) {
                    const Move castle(
                        index,
                        moveSide == Color::White ? 2 : 58,
                        MoveType::CastleToCFile
                    );
                    if (getCastlingInfo(position, castle).has_value()) {
                        moves.emplace_back(castle);
                    }
                }
                if (position.getCastlingRights().hasRight(moveSide, CastleSide::GFile)) {
                    const Move castle(
                        index,
                        moveSide == Color::White ? 6 : 62,
                        MoveType::CastleToGFile
                    );
                    if (getCastlingInfo(position, castle).has_value()) {
                        moves.emplace_back(castle);
                    }
                }
                break;
            }

            case PieceType::Bishop:
                addRows(moves, position, index, moveSide, true);
                break;
            case PieceType::Rook:
                addRows(moves, position, index, moveSide, false);
                break;
            case PieceType::Queen:
                addRows(moves, position, index, moveSide, true);
                addRows(moves, position, index, moveSide, false);
                break;
            case PieceType::Pawn: {
                static constexpr PieceType promotionTypes[] = {
                    PieceType::Queen,
                    PieceType::Rook,
                    PieceType::Bishop,
                    PieceType::Knight
                };

                const int direction = moveSide == Color::White ? 1 : -1;
                const int startLine = moveSide == Color::White ? 1 : 6;
                const int promotionLine = moveSide == Color::White ? 7 : 0;
                const int enPassantLine = moveSide == Color::White ? 4 : 3;
                const int nextLine = i + direction;

                if (nextLine >= 0 && nextLine < 8) {
                    const int forward = nextLine * 8 + j;
                    if (!position.getBoard().getPiece(forward).has_value()) {
                        if (nextLine == promotionLine) {
                            for (PieceType promotion : promotionTypes) {
                                moves.emplace_back(index, forward, MoveType::Promotion, promotion);
                            }
                        } else {
                            moves.emplace_back(index, forward, MoveType::Basic);

                            if (i == startLine) {
                                const int doubleDestination = (i + 2 * direction) * 8 + j;
                                if (!position.getBoard().getPiece(doubleDestination).has_value()) {
                                    moves.emplace_back(index, doubleDestination, MoveType::DoublePush);
                                }
                            }
                        }
                    }

                    for (const int columnOffset : {-1, 1}) {
                        const int targetColumn = j + columnOffset;
                        if (targetColumn < 0 || targetColumn >= 8) {
                            continue;
                        }

                        const int destination = nextLine * 8 + targetColumn;
                        const std::optional<Piece> target = position.getBoard().getPiece(destination);

                        if (target.has_value()) {
                            if (target->getColor() == moveSide || target->getType() == PieceType::King) {
                                continue;
                            }

                            if (nextLine == promotionLine) {
                                for (PieceType promotion : promotionTypes) {
                                    moves.emplace_back(
                                        index,
                                        destination,
                                        MoveType::PromotionCapture,
                                        promotion
                                    );
                                }
                            } else {
                                moves.emplace_back(index, destination, MoveType::Capture);
                            }
                        } else if (i == enPassantLine &&
                                   position.getEnPassant().has_value() &&
                                   *position.getEnPassant() == destination) {
                            moves.emplace_back(index, destination, MoveType::EnPassant);
                        }
                    }
                }
                break;
            }

            default:
                return;
        }
    }
}

bool Rules::isSquareAttacked(const Position& position, int square, Color attackerColor) const {
    if (square < 0 || square > 63) {
        throw std::out_of_range("Wrong index");
    }

    std::pair<int, int> knightPositions[] =
        {{1, 2}, {-1, 2}, {1, -2}, {-1, -2},{2, 1}, {-2, 1}, {2, -1}, {-2, -1}};
    std::pair<int, int> kingPositions[] =
    {{1, 0}, {-1, 0}, {0, -1}, {0, 1}, {1, -1}, {-1, -1},{1, 1}, {-1, 1}};
    const int line = square / 8;
    const int col = square % 8;

    // Pawns
    switch (attackerColor) {
        case Color::White:
            if (line > 0 && col != 7 && position.getBoard().getPiece(square - 7).has_value()) {
                if (position.getBoard().getPiece(square - 7)->getType() == PieceType::Pawn
                    && position.getBoard().getPiece(square - 7)->getColor() == Color::White) {
                    return true;
                }
            }
            if (line > 0 && col != 0 && position.getBoard().getPiece(square - 9).has_value()) {
                if (position.getBoard().getPiece(square - 9)->getType() == PieceType::Pawn
                    && position.getBoard().getPiece(square - 9)->getColor() == Color::White) {
                    return true;
                }
            }
            break;
        case Color::Black:
            if (line < 7 && col != 7 && position.getBoard().getPiece(square + 9).has_value()) {
                if (position.getBoard().getPiece(square + 9)->getType() == PieceType::Pawn
                    && position.getBoard().getPiece(square + 9)->getColor() == Color::Black) {
                    return true;
                    }
            }
            if (line < 7 && col != 0 && position.getBoard().getPiece(square + 7).has_value()) {
                if (position.getBoard().getPiece(square + 7)->getType() == PieceType::Pawn
                    && position.getBoard().getPiece(square + 7)->getColor() == Color::Black) {
                    return true;
                    }
            }
    }

    // Knights
    for (auto [i, j] : knightPositions) {
        if (0 <= line + i && line + i < 8 && 0 <= col + j && col + j < 8) {
            if (position.getBoard().getPiece((line + i) * 8 + col + j).has_value()) {
                if (position.getBoard().getPiece((line + i) * 8 + col + j)->getType() == PieceType::Knight
                    && position.getBoard().getPiece((line + i) * 8 + col + j)->getColor() == attackerColor) {
                    return true;
                }
            }
        }
    }

    //King
    for (auto [i, j] : kingPositions) {
        if (0 <= line + i && line + i < 8 && 0 <= col + j && col + j < 8) {
            if (position.getBoard().getPiece((line + i) * 8 + col + j).has_value()) {
                if (position.getBoard().getPiece((line + i) * 8 + col + j)->getType() == PieceType::King
                    && position.getBoard().getPiece((line + i) * 8 + col + j)->getColor() == attackerColor) {
                    return true;
                    }
            }
        }
    }

    // Lines & columns
    int i = line - 1;
    while (i >= 0) {
        int attackerIndex = i * 8 + col;
        RayCheck rc = checkRaySquare(position, attackerColor, attackerIndex, false);
        if (rc == RayCheck::Attacked) {
            return true;
        }
        if (rc == RayCheck::Blocked) {
            break;
        }
        --i;
    }
    i = line + 1;
    while (i < 8) {
        int attackerIndex = i * 8 + col;
        RayCheck rc = checkRaySquare(position, attackerColor, attackerIndex, false);
        if (rc == RayCheck::Attacked) {
            return true;
        }
        if (rc == RayCheck::Blocked) {
            break;
        }
        ++i;
    }
    int j = col - 1;
    while (j >= 0) {
        int attackerIndex = line * 8 + j;
        RayCheck rc = checkRaySquare(position, attackerColor, attackerIndex, false);
        if (rc == RayCheck::Attacked) {
            return true;
        }
        if (rc == RayCheck::Blocked) {
            break;
        }
        --j;
    }
    j = col + 1;
    while (j < 8) {
        int attackerIndex = line * 8 + j;
        RayCheck rc = checkRaySquare(position, attackerColor, attackerIndex, false);
        if (rc == RayCheck::Attacked) {
            return true;
        }
        if (rc == RayCheck::Blocked) {
            break;
        }
        ++j;
    }

    // Diagonals
    i = line - 1;
    j = col - 1;
    while (i >= 0 && j >= 0) {
        int attackerIndex = i * 8 + j;
        RayCheck rc = checkRaySquare(position, attackerColor, attackerIndex, true);
        if (rc == RayCheck::Attacked) {
            return true;
        }
        if (rc == RayCheck::Blocked) {
            break;
        }
        --i;
        --j;
    }
    i = line + 1;
    j = col - 1;
    while (i < 8 && j >= 0) {
        int attackerIndex = i * 8 + j;
        RayCheck rc = checkRaySquare(position, attackerColor, attackerIndex, true);
        if (rc == RayCheck::Attacked) {
            return true;
        }
        if (rc == RayCheck::Blocked) {
            break;
        }
        ++i;
        --j;
    }
    i = line - 1;
    j = col + 1;
    while (i >= 0 && j < 8) {
        int attackerIndex = i * 8 + j;
        RayCheck rc = checkRaySquare(position, attackerColor, attackerIndex, true);
        if (rc == RayCheck::Attacked) {
            return true;
        }
        if (rc == RayCheck::Blocked) {
            break;
        }
        --i;
        ++j;
    }
    i = line + 1;
    j = col + 1;
    while (i < 8 && j < 8) {
        int attackerIndex = i * 8 + j;
        RayCheck rc = checkRaySquare(position, attackerColor, attackerIndex, true);
        if (rc == RayCheck::Attacked) {
            return true;
        }
        if (rc == RayCheck::Blocked) {
            break;
        }
        ++i;
        ++j;
    }

    return false;
}

std::vector<bool> Rules::getAllAttacks(const Position& position, Color attackerColor) const {
    std::vector<bool> attacks(64, false);
    for (int square = 0; square < 64; ++square) {
        attacks[square] = isSquareAttacked(position, square, attackerColor);
    }
    return attacks;
}

bool Rules::isInCheck(const Position& position, Color color) const {
    std::optional<int> kingPosition = position.getKingSquare(color);
    if (!kingPosition.has_value()) {
        return false;
    }
    return isSquareAttacked(position, kingPosition.value(), color == Color::Black ? Color::White : Color::Black);
}

std::vector<Move> Rules::generatePseudoLegalMoves(const Position& position) const {
    std::vector<Move> moves;
    for (int i = 0; i < 64; ++i) {
        const std::optional<Piece> piece = position.getBoard().getPiece(i);
        if (!piece.has_value()) {
            continue;
        }
        if (piece->getColor() != position.getMoveSide()) {
            continue;
        }
        addMoves(moves, position, i, position.getMoveSide());
    }
    return moves;
}

std::vector<Move> Rules::generateLegalMoves(const Position& position) const {
    const std::vector<Move> moves = generatePseudoLegalMoves(position);
    std::vector<Move> legalMoves;
    const Color movingSide = position.getMoveSide();
    const Color opponent = movingSide == Color::White ? Color::Black : Color::White;

    for (const Move& move : moves) {
        const bool castling =
            move.getMoveType() == MoveType::CastleToGFile ||
            move.getMoveType() == MoveType::CastleToCFile;

        if (castling) {
            const std::optional<CastlingInfo> info = getCastlingInfo(position, move);
            if (!info.has_value() || isSquareAttacked(position, info->kingFrom, opponent)) {
                continue;
            }

            if (info->kingFrom != info->kingTo) {
                const int step = info->kingTo > info->kingFrom ? 1 : -1;
                bool crossesAttackedSquare = false;

                for (int square = info->kingFrom + step; square != info->kingTo; square += step) {
                    Board transitBoard = position.getBoard();
                    transitBoard.removePiece(info->kingFrom);
                    transitBoard.removePiece(info->rookFrom);

                    if (info->rookTo != square) {
                        const bool rookPlaced = transitBoard.placePiece(
                            Piece(movingSide, PieceType::Rook),
                            info->rookTo
                        );
                        if (!rookPlaced) {
                            crossesAttackedSquare = true;
                            break;
                        }
                    }

                    const bool kingPlaced = transitBoard.placePiece(
                        Piece(movingSide, PieceType::King),
                        square
                    );
                    if (!kingPlaced) {
                        crossesAttackedSquare = true;
                        break;
                    }

                    const Position transitPosition(transitBoard, movingSide);
                    if (isSquareAttacked(transitPosition, square, opponent)) {
                        crossesAttackedSquare = true;
                        break;
                    }
                }

                if (crossesAttackedSquare) {
                    continue;
                }
            }
        }

        Position nextPosition = position;
        if (!nextPosition.applyMove(move)) {
            continue;
        }
        if (!isInCheck(nextPosition, movingSide)) {
            legalMoves.emplace_back(move);
        }
    }
    return legalMoves;
}

bool Rules::isLegalMove(const Position& position, const Move& move) const {
    const std::vector<Move> moves = generateLegalMoves(position);
    for (const Move& m : moves) {
        if (m == move) {
            return true;
        }
    }
    return false;
} // too long

bool Rules::isCheckmate(const Position& position) const {
    return isInCheck(position, position.getMoveSide()) &&
           generateLegalMoves(position).empty();
}

bool Rules::isStalemate(const Position& position) const {
    return !isInCheck(position, position.getMoveSide()) &&
           generateLegalMoves(position).empty();
}

PositionStatus Rules::getStatus(const Position& position) const {
    std::optional<int> whiteKing = position.getKingSquare(Color::White);
    std::optional<int> blackKing = position.getKingSquare(Color::Black);
    if (!whiteKing.has_value() || !blackKing.has_value()) {
        return PositionStatus::Invalid;
    }

    bool inCheck = isInCheck(position, position.getMoveSide());
    std::vector<Move> legalMoves = generateLegalMoves(position);
    if (!inCheck && legalMoves.empty()) {
        return PositionStatus::Stalemate;
    }
    if (inCheck && legalMoves.empty()) {
        return PositionStatus::Checkmate;
    }
    if (inCheck) {
        return PositionStatus::Check;
    }

    return PositionStatus::Ongoing;
}
