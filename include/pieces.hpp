#pragma once
#include "board.hpp"

// 前提：a、b 合法，a 上有对应棋子。attacks 不检查目标阵营。
class PieceRule {
public:
    virtual ~PieceRule() = default;
    virtual bool attacks(const Board& board, Square a, Square b) const = 0;
    // 除兵以外，普通步与攻击的几何和路径条件相同。Rules 另查目标阵营。
    virtual bool canReach(const Board& board, Square a, Square b) const {
        return attacks(board, a, b);
    }
};
const PieceRule& ruleFor(Kind k);
