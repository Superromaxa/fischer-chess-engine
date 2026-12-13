#include "Game.h"

namespace {
Position createClassicalPosition() {
    Board board;
    const PieceType backRank[] = {
        PieceType::Rook,
        PieceType::Knight,
        PieceType::Bishop,
        PieceType::Queen,
        PieceType::King,
        PieceType::Bishop,
        PieceType::Knight,
        PieceType::Rook
    };

    for (int file = 0; file < 8; ++file) {
        board.placePiece(Piece(Color::White, backRank[file]), file);
        board.placePiece(Piece(Color::White, PieceType::Pawn), 8 + file);
        board.placePiece(Piece(Color::Black, PieceType::Pawn), 48 + file);
        board.placePiece(Piece(Color::Black, backRank[file]), 56 + file);
    }

    return Position(
        board,
        Color::White,
        CastlingRights(7, 0, 63, 56)
    );
}

char pieceSymbol(const std::optional<Piece>& piece) {
    if (!piece.has_value()) {
        return '-';
    }
    switch (piece->getType()) {
        case PieceType::Bishop:
            if (piece->getColor() == Color::White) {
                return 'B';
            }
            return 'b';
        case PieceType::King:
            if (piece->getColor() == Color::White) {
                return 'K';
            }
            return 'k';
        case PieceType::Knight:
            if (piece->getColor() == Color::White) {
                return 'N';
            }
            return 'n';
        case PieceType::Pawn:
            if (piece->getColor() == Color::White) {
                return 'P';
            }
            return 'p';
        case PieceType::Queen:
            if (piece->getColor() == Color::White) {
                return 'Q';
            }
            return 'q';
        case PieceType::Rook:
            if (piece->getColor() == Color::White) {
                return 'R';
            }
            return 'r';
        default:
            return '.';
    }
}

std::string positionKey(const Position& position) {
    std::string key;
    key.reserve(96);

    for (int index = 0; index < 64; ++index) {
        const std::optional<Piece> piece = position.getBoard().getPiece(index);
        key += pieceSymbol(piece);
    }

    key += '|';
    key += position.getMoveSide() == Color::White ? 'w' : 'b';

    auto appendSquare = [&](const std::optional<int>& square) {
        key += '|';
        if (square.has_value()) {
            key += std::to_string(*square);
        } else {
            key += '-';
        }
    };

    const CastlingRights& rights = position.getCastlingRights();
    appendSquare(rights.getRookSquare(Color::White, CastleSide::GFile));
    appendSquare(rights.getRookSquare(Color::White, CastleSide::CFile));
    appendSquare(rights.getRookSquare(Color::Black, CastleSide::GFile));
    appendSquare(rights.getRookSquare(Color::Black, CastleSide::CFile));
    appendSquare(position.getEnPassant());

    return key;
}

bool hasInsufficientMaterial(const Position& position) {
    int knights = 0;
    int bishops = 0;
    std::optional<int> bishopSquareColor;

    for (int index = 0; index < 64; ++index) {
        const std::optional<Piece> piece = position.getBoard().getPiece(index);
        if (!piece.has_value() || piece->getType() == PieceType::King) {
            continue;
        }

        switch (piece->getType()) {
            case PieceType::Knight:
                ++knights;
                break;
            case PieceType::Bishop: {
                ++bishops;
                const int squareColor = (index / 8 + index % 8) % 2;
                if (!bishopSquareColor.has_value()) {
                    bishopSquareColor = squareColor;
                } else if (*bishopSquareColor != squareColor) {
                    return false;
                }
                break;
            }
            default:
                return false;
        }
    }

    if (knights == 0) {
        return true;
    }
    return knights == 1 && bishops == 0;
}

}

Game::Game() : position(createClassicalPosition()) {
    ++states[positionKey(position)];
    updateStatus();
}

Game::Game(const Position& position): position(position) {
    ++states[positionKey(position)];
    updateStatus();
}

void Game::updateStatus() {
    const PositionStatus positionStatus = rules.getStatus(position);
    switch (positionStatus) {
        case PositionStatus::Invalid:
            gameStatus = GameStatus::Invalid;
            return;
        case PositionStatus::Ongoing:
            break;
        case PositionStatus::Check:
            break;
        case PositionStatus::Checkmate:
            if (position.getMoveSide() == Color::White) {
                gameStatus = GameStatus::BlackWon;
            } else {
                gameStatus = GameStatus::WhiteWon;
            }
            return;
        case PositionStatus::Stalemate:
            gameStatus = GameStatus::DrawByStalemate;
            return;
    }

    if (hasInsufficientMaterial(position)) {
        gameStatus = GameStatus::DrawByInsufficientMaterial;
        return;
    }

    const std::string key = positionKey(position);
    const auto occurrence = states.find(key);
    if (occurrence != states.end() && occurrence->second >= 3) {
        gameStatus = GameStatus::DrawByRepetition;
        return;
    }

    if (position.getHalfMoveClock() >= 100) {
        gameStatus = GameStatus::DrawByFiftyMoveRule;
        return;
    }

    gameStatus = GameStatus::Ongoing;
}

const Position& Game::getPosition() const {
    return position;
}
std::vector<Move> Game::getLegalMoves() const {
    if (gameStatus != GameStatus::Ongoing) {
        return {};
    }
    return rules.generateLegalMoves(position);
}
bool Game::makeMove(const Move& move) {
    if (gameStatus != GameStatus::Ongoing) {
        return false;
    }
    if (!rules.isLegalMove(position, move)) {
        return false;
    }
    bool success = position.applyMove(move);
    if (success) {
        moveHistory.emplace_back(move);
        std::string key = positionKey(position);
        ++states[key];
        updateStatus();
        return true;
    }
    return false;
}
GameStatus Game::getResult() const {
    return gameStatus;
}
const std::vector<Move>& Game::getMoveHistory() const {
    return moveHistory;
}
