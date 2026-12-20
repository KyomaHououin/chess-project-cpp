#include "pieces.hpp"
#include <cstdlib>
#include <stdexcept>

class RookRule : public PieceRule {
public:
    bool attacks(const Board& b, Square a, Square t) const override {
        bool straight = a.file == t.file || a.rank == t.rank;
        return straight && !(a == t) && b.clearPath(a, t);
    }
};

class KnightRule : public PieceRule {
public:
    bool attacks(const Board&, Square a, Square t) const override {
        int dx = std::abs(t.file - a.file);
        int dy = std::abs(t.rank - a.rank);
        return (dx == 1 && dy == 2) || (dx == 2 && dy == 1);
    }
};

class BishopRule : public PieceRule {
public:
    bool attacks(const Board& b, Square a, Square t) const override {
        bool diagonal = std::abs(t.file - a.file) == std::abs(t.rank - a.rank);
        return diagonal && b.clearPath(a, t);
    }
};

class QueenRule : public PieceRule {
public:
    bool attacks(const Board& b, Square a, Square t) const override {
        // clearPath 只接受非零的直线或对角线，恰好覆盖后的走法。
        return b.clearPath(a, t);
    }
};

class PawnRule : public PieceRule {
public:
    bool attacks(const Board& b, Square a, Square t) const override {
        int step = b.at(a).color == Color::White ? 1 : -1;
        return t.rank - a.rank == step && std::abs(t.file - a.file) == 1;
    }
    bool canReach(const Board& b, Square a, Square t) const override {
        // Rules 已排除己方目标。本示例暂不处理吃过路兵。
        if (!b.at(t).empty()) return attacks(b, a, t);
        if (a.file != t.file) return false;
        bool white = b.at(a).color == Color::White;
        int step = white ? 1 : -1;
        if (t.rank - a.rank == step) return true;
        int start = white ? 1 : 6;
        return a.rank == start && t.rank - a.rank == 2 * step
            && b.clearPath(a, t);
    }
};

class KingRule : public PieceRule {
public:
    bool attacks(const Board&, Square a, Square t) const override {
        return !(a == t) && std::abs(a.file - t.file) <= 1
                         && std::abs(a.rank - t.rank) <= 1;
    }
};

const PieceRule& ruleFor(Kind k) {
    static const RookRule rook;
    static const PawnRule pawn;
    static const KingRule king;
    static const KnightRule knight;
    static const BishopRule bishop;
    static const QueenRule queen;
    switch (k) {
        case Kind::Rook: return rook;
        case Kind::Pawn: return pawn;
        case Kind::King: return king;
        case Kind::Knight: return knight;
        case Kind::Bishop: return bishop;
        case Kind::Queen: return queen;
        default: throw std::logic_error("no rule for this kind");
    }
}
