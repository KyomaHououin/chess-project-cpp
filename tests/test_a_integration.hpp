#pragma once
#include "test_a.hpp"
#include "game.hpp"

// 等 B 提供 rules.hpp 和 Rules::tryStep 后再接入团队测试。
namespace testA {
inline void checkGameMoves() {
    const Position start = initialPosition();
    const Square b1{1,0}, c3{2,2}, d2{3,1};
    Game rejected(start);
    assert(rejected.tryMove({b1,d2}) == Result::Friendly);
    assert(rejected.getHistory().empty() && rejected.getCurrentPlayer() == W);
    assert(rejected.getPiece(1,0) == Piece(Kind::Knight,W));
    assert(rejected.getPiece(3,1) == Piece(Kind::Pawn,W));
    Game game(start);
    assert(game.tryMove({b1,c3}) == Result::Ok);
    assert(game.getPiece(1,0).empty() && game.getCurrentPlayer() == B);
    assert(game.getPiece(2,2) == Piece(Kind::Knight,W));
    assert(game.plies() == 1 && game.getHistory().front() == Move(b1,c3));
    assert(game.tryMove({{0,6},{0,5}}) == Result::Ok);
    assert(game.plies() == 2 && game.getCurrentPlayer() == W);
}

// 只验证特殊步依赖的路径和攻击格。完整走法由 B 的裁判处理。
inline void checkSpecialAttacks() {
    Rules rules;
    Board b;
    const Square e1{4,0}, f1{5,0}, g1{6,0}, h1{7,0};
    b.put(e1, {Kind::King,W});
    b.put(h1, {Kind::Rook,W});
    b.put({0,7}, {Kind::King,B});
    b.put({5,7}, {Kind::Rook,B});
    assert(b.clearPath(e1,h1));
    assert(ruleFor(Kind::King).attacks(b,e1,f1) && !rules.attacked(b,g1,B));
    assert(!ruleFor(Kind::King).attacks(b,e1,g1));
    assert(!rules.attacked(b,e1,B) && rules.attacked(b,f1,B));
    b.put({5,7}, Piece{});
    b.put({1,7}, {Kind::Rook,B});
    assert(!rules.attacked(b,f1,B));
    b.put(g1, {Kind::Knight,W});
    assert(!b.clearPath(e1,h1));

    Board line;
    const Square e5{4,4}, f5{5,4}, g5{6,4}, g6{6,5};
    line.put({0,7}, {Kind::King,B});
    line.put(e5, {Kind::King,W});
    line.put(f5, {Kind::Pawn,W});
    line.put(g5, {Kind::Pawn,B});
    line.put({7,4}, {Kind::Rook,B});
    Board trial = line;
    trial.put(f5, Piece{});
    trial.put(g5, Piece{});
    trial.put(g6, {Kind::Pawn,W});
    assert(rules.attacked(trial,e5,B) && !rules.attacked(line,e5,B));
}

// A19 的独立对照：标准开局前四层只需普通步，不能用于任意特殊局面。
inline void countOpening(const Rules& rules, const Position& p, int depth, int counts[4]) {
    for (int i = 0; i < 64; ++i) {
        Square from{i % 8, i / 8};
        Piece piece = p.board.at(from);
        if (piece.empty() || piece.color != p.turn) continue;
        for (int j = 0; j < 64; ++j) {
            Square to{j % 8, j / 8};
            Position next;
            if (rules.tryStep(p, {from,to}, next) != Result::Ok) continue;
            ++counts[depth];
            if (depth < 3) countOpening(rules, next, depth + 1, counts);
        }
    }
}

inline void checkOpening() {
    const Position start = initialPosition();
    const Rules rules;
    const Square e2{4,1}, b1{1,0};
    for (int i = 0; i < 64; ++i) {
        Square to{i % 8, i / 8};
        Position out;
        bool pawn = rules.tryStep(start, {e2,to}, out) == Result::Ok;
        bool knight = rules.tryStep(start, {b1,to}, out) == Result::Ok;
        assert(pawn == (to == Square{4,2} || to == Square{4,3}));
        assert(knight == (to == Square{0,2} || to == Square{2,2}));
    }
    int counts[4] = {};
    countOpening(rules, start, 0, counts);
    const int expected[] = {20, 400, 8902, 197281};
    for (int i = 0; i < 4; ++i) {
        std::cout << "Opening depth " << i + 1 << ": " << counts[i] << '\n';
        assert(counts[i] == expected[i]);
    }
}

inline void runIntegration() {
    checkGameMoves();
    checkSpecialAttacks();
    checkOpening();
    std::cout << "Game, attacks and opening checks passed.\n";
}
} // namespace testA
