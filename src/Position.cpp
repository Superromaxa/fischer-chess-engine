#include "Position.h"
#include <stdexcept>

namespace {
bool isPromotionPiece(PieceType type) {
    return type == PieceType::Queen ||
           type == PieceType::Rook ||
           type == PieceType::Bishop ||
           type == PieceType::Knight;
}

bool isPromotionRank(Color color, int index) {
    return color == Color::White ? index >= 56 : index <= 7;
}

Color oppositeColor(Color color) {
    return color == Color::White ? Color::Black : Color::White;
}
}

//=======================
// CastlingRights methods
//=======================

CastlingRights::CastlingRights() {}

CastlingRights::CastlingRights(
    std::optional<int> whiteGSideRook,
    std::optional<int> whiteCSideRook,
    std::optional<int> blackGSideRook,
    std::optional<int> blackCSideRook
    ) : whiteGSideRook(whiteGSideRook), whiteCSideRook(whiteCSideRook), blackGSideRook(blackGSideRook), blackCSideRook(blackCSideRook) {}

bool CastlingRights::hasRight(Color color, CastleSide castleSide) const {
    switch (castleSide) {
        case CastleSide::CFile:
            if (color == Color::White) {
                return whiteCSideRook.has_value();
            }
            return blackCSideRook.has_value();
        case CastleSide::GFile:
            if (color == Color::White) {
                return whiteGSideRook.has_value();
            }
            return blackGSideRook.has_value();
        default:
            throw std::logic_error("Wrong CastleSide");
    }
}

std::optional<int> CastlingRights::getRookSquare(Color color, CastleSide castleSide) const {
    switch (castleSide) {
        case CastleSide::CFile:
            if (color == Color::White) {
                return whiteCSideRook;
            }
            return blackCSideRook;
        case CastleSide::GFile:
            if (color == Color::White) {
                return whiteGSideRook;
            }
            return blackGSideRook;
        default:
            throw std::logic_error("Wrong CastleSide");
    }
}

void CastlingRights::revoke(Color color, CastleSide castleSide) {
    switch (castleSide) {
        case CastleSide::CFile:
            if (color == Color::White) {
                whiteCSideRook.reset();
                return;
            }
            blackCSideRook.reset();
            break;
        case CastleSide::GFile:
            if (color == Color::White) {
                whiteGSideRook.reset();
                return;
            }
            blackGSideRook.reset();
            break;
        default:
            throw std::logic_error("Wrong CastleSide");
    }
}

void CastlingRights::revokeAll(Color color) {
    if (color == Color::White) {
        whiteCSideRook.reset();
        whiteGSideRook.reset();
        return;
    }
    blackCSideRook.reset();
    blackGSideRook.reset();
}

//=================
// Position methods
//=================

Position::Position(): board{}, enPassant(), castlingRights{} {}

Position::Position(
    const Board& board,
    Color moveSide,
    CastlingRights castlingRights,
    int halfmoveClock,
    int fullmoveNumber
    ) : board(board),
        moveSide(moveSide),
        castlingRights(castlingRights),
        halfmoveClock(halfmoveClock),
        fullmoveNumber(fullmoveNumber) {
    if (halfmoveClock < 0) {
        throw std::invalid_argument("Halfmove clock cannot be negative");
    }
    if (fullmoveNumber < 1) {
        throw std::invalid_argument("Fullmove number must be positive");
    }
    for (int i = 0; i < 64; ++i) {
        if (board.getPiece(i).has_value() && board.getPiece(i)->getType() == PieceType::King && board.getPiece(i)->getColor() == Color::White) {
            whiteKingSquare = i;
        }
        if (board.getPiece(i).has_value() && board.getPiece(i)->getType() == PieceType::King && board.getPiece(i)->getColor() == Color::Black) {
            blackKingSquare = i;
        }
    }
}

const Board& Position::getBoard() const {
    return board;
}

Color Position::getMoveSide() const {
    return moveSide;
}

std::optional<int> Position::getEnPassant() const {
    return enPassant;
}

int Position::getHalfMoveClock() const {
    return halfmoveClock;
}

int Position::getFullMoveNumber() const {
    return fullmoveNumber;
}

const CastlingRights& Position::getCastlingRights() const {
    return castlingRights;
}

bool Position::applyMove(const Move& move) {
    const int from = move.getFrom();
    const int to = move.getTo();

    if (from < 0 || from >= 64 || to < 0 || to >= 64) {
        throw std::out_of_range("Move indices must be in the range [0, 63]");
    }
    if (move.getMoveType() != MoveType::CastleToCFile && move.getMoveType() != MoveType::CastleToGFile) {
        if (from == to) {
            return false;
        }
    }

    const std::optional<Piece> movingPiece = board.getPiece(from);
    const std::optional<Piece> targetPiece = board.getPiece(to);

    if (!movingPiece.has_value() || movingPiece->getColor() != moveSide) {
        return false;
    }

    const bool pawnMove = movingPiece->getType() == PieceType::Pawn;
    bool capture = false;
    std::optional<int> nextEnPassant;

    auto applyCastling = [&](CastleSide side) -> bool {
        if (!castlingRights.hasRight(moveSide, side) || move.getPromotionType().has_value()) {
            return false;
        }
        if (movingPiece->getType() != PieceType::King) {
            return false;
        }

        const int rankOffset = moveSide == Color::White ? 0 : 56;
        const int kingTo = rankOffset + (side == CastleSide::GFile ? 6 : 2);
        const int rookTo = rankOffset + (side == CastleSide::GFile ? 5 : 3);

        if (to != kingTo || from < rankOffset || from > rankOffset + 7) {
            return false;
        }

        const std::optional<int> rookSquare = castlingRights.getRookSquare(moveSide, side);
        if (!rookSquare.has_value() || *rookSquare < rankOffset || *rookSquare > rankOffset + 7) {
            return false;
        }
        if ((side == CastleSide::GFile && *rookSquare <= from) ||
            (side == CastleSide::CFile && *rookSquare >= from)) {
            return false;
        }

        const std::optional<Piece> rookPiece = board.getPiece(*rookSquare);
        if (!rookPiece.has_value() ||
            rookPiece->getType() != PieceType::Rook ||
            rookPiece->getColor() != moveSide) {
            return false;
        }

        auto occupiedByOtherPiece = [&](int square) {
            if (square == from || square == *rookSquare) {
                return false;
            }
            return board.getPiece(square).has_value();
        };

        if (occupiedByOtherPiece(kingTo) || occupiedByOtherPiece(rookTo)) {
            return false;
        }

        board.removePiece(from);
        board.removePiece(*rookSquare);

        const bool kingPlaced = board.placePiece(*movingPiece, kingTo);
        const bool rookPlaced = board.placePiece(*rookPiece, rookTo);
        if (!kingPlaced || !rookPlaced) {
            throw std::logic_error("Failed to apply a validated castling move");
        }

        return true;
    };

    switch (move.getMoveType()) {
        case MoveType::Basic:
            if (targetPiece.has_value() || move.getPromotionType().has_value()) {
                return false;
            }
            if (pawnMove && isPromotionRank(moveSide, to)) {
                return false;
            }
            if (!board.movePiece(from, to)) {
                return false;
            }
            break;

        case MoveType::Capture:
            if (!targetPiece.has_value() ||
                targetPiece->getColor() == moveSide ||
                move.getPromotionType().has_value()) {
                return false;
            }
            if (pawnMove && isPromotionRank(moveSide, to)) {
                return false;
            }
            if (!board.movePiece(from, to)) {
                return false;
            }
            capture = true;
            break;

        case MoveType::DoublePush:
            if (!pawnMove || targetPiece.has_value() || move.getPromotionType().has_value()) {
                return false;
            }
            if (moveSide == Color::White) {
                if (from < 8 || from > 15 || to != from + 16 || board.getPiece(from + 8).has_value()) {
                    return false;
                }
                nextEnPassant = from + 8;
            } else {
                if (from < 48 || from > 55 || to != from - 16 || board.getPiece(from - 8).has_value()) {
                    return false;
                }
                nextEnPassant = from - 8;
            }
            if (!board.movePiece(from, to)) {
                return false;
            }
            break;

        case MoveType::EnPassant:
            if (!pawnMove || targetPiece.has_value() || !enPassant.has_value() ||
                to != *enPassant || move.getPromotionType().has_value() ||
                std::abs((to % 8) - (from % 8)) != 1) {
                return false;
            }
            {
                const int expectedDifference = moveSide == Color::White ? 8 : -8;
                const int capturedIndex = moveSide == Color::White ? to - 8 : to + 8;
                const std::optional<Piece> capturedPiece = board.getPiece(capturedIndex);

                if (to - from != expectedDifference - 1 && to - from != expectedDifference + 1) {
                    return false;
                }
                if (!capturedPiece.has_value() ||
                    capturedPiece->getType() != PieceType::Pawn ||
                    capturedPiece->getColor() == moveSide) {
                    return false;
                }

                board.removePiece(capturedIndex);
                if (!board.movePiece(from, to)) {
                    throw std::logic_error("Failed to apply a validated en passant move");
                }
            }
            capture = true;
            break;

        case MoveType::CastleToGFile:
            if (!applyCastling(CastleSide::GFile)) {
                return false;
            }
            break;

        case MoveType::CastleToCFile:
            if (!applyCastling(CastleSide::CFile)) {
                return false;
            }
            break;

        case MoveType::Promotion:
            if (!pawnMove || targetPiece.has_value() ||
                !move.getPromotionType().has_value() ||
                !isPromotionPiece(*move.getPromotionType()) ||
                !isPromotionRank(moveSide, to) ||
                to - from != (moveSide == Color::White ? 8 : -8)) {
                return false;
            }
            board.removePiece(from);
            if (!board.placePiece(Piece(moveSide, *move.getPromotionType()), to)) {
                throw std::logic_error("Failed to apply a validated promotion move");
            }
            break;

        case MoveType::PromotionCapture:
            if (!pawnMove || !targetPiece.has_value() ||
                targetPiece->getColor() == moveSide ||
                !move.getPromotionType().has_value() ||
                !isPromotionPiece(*move.getPromotionType()) ||
                !isPromotionRank(moveSide, to) ||
                std::abs((to % 8) - (from % 8)) != 1) {
                return false;
            }
            {
                const int expectedDifference = moveSide == Color::White ? 8 : -8;
                if (to - from != expectedDifference - 1 && to - from != expectedDifference + 1) {
                    return false;
                }
            }
            board.removePiece(from);
            board.removePiece(to);
            if (!board.placePiece(Piece(moveSide, *move.getPromotionType()), to)) {
                throw std::logic_error("Failed to apply a validated promotion capture");
            }
            capture = true;
            break;

        default:
            throw std::logic_error("Unknown MoveType value");
    }

    enPassant = nextEnPassant;
    if (movingPiece->getType() == PieceType::Rook) {
        const auto gRook =
            castlingRights.getRookSquare(moveSide, CastleSide::GFile);
        const auto cRook =
            castlingRights.getRookSquare(moveSide, CastleSide::CFile);

        if (gRook.has_value() && from == *gRook) {
            castlingRights.revoke(moveSide, CastleSide::GFile);
        }

        if (cRook.has_value() && from == *cRook) {
            castlingRights.revoke(moveSide, CastleSide::CFile);
        }
    }
    if (movingPiece->getType() == PieceType::King) {
        castlingRights.revokeAll(moveSide);
    }
    if (targetPiece.has_value() && targetPiece->getType() == PieceType::Rook && targetPiece->getColor() != moveSide) {
        Color c = targetPiece->getColor();

        if (to == castlingRights.getRookSquare(c, CastleSide::GFile)) {
            castlingRights.revoke(c, CastleSide::GFile);
        }
        if (to == castlingRights.getRookSquare(c, CastleSide::CFile)) {
            castlingRights.revoke(c, CastleSide::CFile);
        }
    }
    if (movingPiece->getType() == PieceType::King) {
        if (movingPiece->getColor() == Color::White) {
            whiteKingSquare = move.getTo();
        }
        if (movingPiece->getColor() == Color::Black) {
            blackKingSquare = move.getTo();
        }
    }

    halfmoveClock = pawnMove || capture ? 0 : halfmoveClock + 1;
    if (moveSide == Color::Black) {
        ++fullmoveNumber;
    }
    moveSide = oppositeColor(moveSide);

    return true;
}

std::optional<int> Position::getKingSquare(Color c) const {
    if (c == Color::White) {
        return whiteKingSquare;
    }
    return blackKingSquare;
}
