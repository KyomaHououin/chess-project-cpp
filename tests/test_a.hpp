#pragma once
#include "pieces.hpp"
#include <cassert>
#include <iostream>
#include <stdexcept>

#ifdef NDEBUG
#error Tests require assertions. Remove NDEBUG.
#endif

namespace testA {
const Color W = Color::White, B = Color::Black;

inline void checkPosition() {
    const Square a1{0,0}, h8{7,7}, e1{4,0}, e8{4,7}, outside{-1,0};
    assert(a1.inside() && h8.inside() && !outside.inside());
    Move empty;
    assert(!empty.from.inside() && !empty.to.inside());
    Move normal{a1,h8}, promote{{0,6},{0,7},Kind::Knight};
    assert(normal.promotion == Kind::None);
    assert(!(promote == Move({0,6},{0,7},Kind::Queen)));

    Position blank;
    assert(blank.board.at(e1).empty());
    assert(!blank.castling.whiteKingSide && !blank.castling.whiteQueenSide);
    assert(!blank.castling.blackKingSide && !blank.castling.blackQueenSide);
    try { blank.board.at(outside); assert(false); }
    catch (const std::out_of_range&) {}
    try { blank.board.put({0,8}, Piece{}); assert(false); }
    catch (const std::out_of_range&) {}
    try { blank.board.kingOf(W); assert(false); }
    catch (const std::logic_error&) {}

    const Position p = initialPosition();
    assert(p.turn == W && p.halfmoveClock == 0 && p.fullmoveNumber == 1);
    assert(!p.enPassantTarget.inside());
    assert(p.castling.whiteKingSide && p.castling.whiteQueenSide);
    assert(p.castling.blackKingSide && p.castling.blackQueenSide);
    assert(p.board.kingOf(W) == e1 && p.board.kingOf(B) == e8);
    const Kind row[] = {Kind::Rook, Kind::Knight, Kind::Bishop, Kind::Queen,
                        Kind::King, Kind::Bishop, Kind::Knight, Kind::Rook};
    for (int f = 0; f < 8; ++f) {
        for (int r = 0; r < 8; ++r) {
            Piece piece = p.board.at({f,r});
            if (r == 0 || r == 7) assert(piece.kind == row[f]);
            else if (r == 1 || r == 6) assert(piece.kind == Kind::Pawn);
            else assert(piece.empty());
            if (!piece.empty()) assert(piece.color == (r < 2 ? W : B));
        }
    }
    Position copy = p;
    copy.board.put(e1, Piece{});
    assert(copy.board.at(e1).empty() && p.board.at(e1).kind == Kind::King);
}

inline void checkPaths() {
    Board b;
    const Square c1{2,0}, d2{3,1}, h6{7,5}, e2{4,1}, e8{4,7};
    assert(!b.clearPath(c1,c1) && !b.clearPath(c1,e2));
    assert(!b.clearPath(c1,{-1,0}) && b.clearPath(c1,d2));
    assert(b.clearPath(e2,e8) && b.clearPath(e8,e2));
    b.put({4,3}, {Kind::Pawn,W});
    assert(!b.clearPath(e2,e8) && !b.clearPath(e8,e2));
    b.put(c1, {Kind::Bishop,W});
    b.put(h6, {Kind::Rook,B});
    assert(b.clearPath(c1,h6) && b.clearPath(h6,c1)); // 终点有子仍可吃
    b.put(d2, {Kind::Pawn,W});
    assert(!b.clearPath(c1,h6) && !b.clearPath(h6,c1));

    Position p = initialPosition();
    const PieceRule& bishop = ruleFor(Kind::Bishop);
    assert(!bishop.attacks(p.board,c1,h6));
    p.board.put(d2, Piece{});
    assert(bishop.attacks(p.board,c1,h6) && !bishop.attacks(p.board,c1,c1));
    assert(!ruleFor(Kind::Rook).attacks(p.board,{0,0},{0,2}));

    Board q;
    const Square d4{3,3};
    q.put(d4, {Kind::Queen,W});
    const PieceRule& queen = ruleFor(Kind::Queen);
    int count = 0;
    for (int f = 0; f < 8; ++f)
        for (int r = 0; r < 8; ++r)
            if (queen.attacks(q,d4,{f,r})) ++count;
    assert(count == 27 && !queen.attacks(q,d4,{4,5}));
    q.put({4,4}, {Kind::Pawn,B});
    assert(queen.attacks(q,d4,{4,4}) && !queen.attacks(q,d4,{5,5}));
}

inline void checkPawnKnightAndKing() {
    Position p = initialPosition();
    const Square e2{4,1}, e3{4,2}, e4{4,3}, e7{4,6}, e5{4,4};
    const PieceRule& pawn = ruleFor(Kind::Pawn);
    assert(pawn.attacks(p.board,e2,{3,2}) && pawn.attacks(p.board,e2,{5,2}));
    assert(!pawn.attacks(p.board,e2,e3) && !pawn.canReach(p.board,e2,{3,2}));
    assert(pawn.canReach(p.board,e2,e3) && pawn.canReach(p.board,e2,e4));
    assert(pawn.attacks(p.board,e7,{3,5}) && !pawn.attacks(p.board,e7,{3,7}));
    assert(pawn.canReach(p.board,e7,e5));
    p.board.put(e3, {Kind::Knight,B});
    p.board.put({4,5}, {Kind::Knight,W});
    assert(!pawn.canReach(p.board,e2,e3) && !pawn.canReach(p.board,e2,e4));
    assert(!pawn.canReach(p.board,e7,e5));

    const Position start = initialPosition();
    const Square b1{1,0}, c3{2,2}, d2{3,1};
    const PieceRule& knight = ruleFor(Kind::Knight);
    assert(knight.attacks(start.board,b1,c3) && knight.attacks(start.board,b1,d2));
    assert(!knight.attacks(start.board,b1,{1,2}));
    assert(knight.attacks(start.board,b1,{0,2}));
    const PieceRule& king = ruleFor(Kind::King);
    assert(king.attacks(start.board,{4,0},{5,0}));
    assert(!king.attacks(start.board,{4,0},{6,0}));
    assert(!king.attacks(start.board,{4,0},{4,0}));
}

inline void run() {
    checkPosition();
    checkPaths();
    checkPawnKnightAndKing();
    std::cout << "Board and six piece checks passed.\n";
}
} // namespace testA
