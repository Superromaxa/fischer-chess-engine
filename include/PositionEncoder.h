#ifndef CHESS_POSITION_ENCODER_H
#define CHESS_POSITION_ENCODER_H

#include <vector>
#include "Position.h"
#include "Rules.h"

class PositionEncoder {
public:
    static constexpr int BoardSize = 64;
    static constexpr int PiecePlaneCount = 12;
    static constexpr int WhiteAttackPlane = 12;
    static constexpr int BlackAttackPlane = 13;
    static constexpr int SideToMovePlane = 14;
    static constexpr int WhiteGSideRookPlane = 15;
    static constexpr int WhiteCSideRookPlane = 16;
    static constexpr int BlackGSideRookPlane = 17;
    static constexpr int BlackCSideRookPlane = 18;
    static constexpr int EnPassantPlane = 19;
    static constexpr int HalfmoveClockPlane = 20;
    static constexpr int PlaneCount = 21;
    static constexpr int EncodedSize = PlaneCount * BoardSize;

    std::vector<float> encode(const Position& position) const;

private:
    Rules rules;
};

#endif // CHESS_POSITION_ENCODER_H
