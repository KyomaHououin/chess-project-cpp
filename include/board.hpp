#pragma once
#include "types.hpp"

class Board {
    Piece cells[8][8]{};  // 先 rank，后 file，默认 64 个空格
public:
    Piece at(Square s) const;
    void put(Square s, Piece p); // 仅用于摆盘与试走
    bool clearPath(Square a, Square b) const;
    Square kingOf(Color side) const;
};

struct CastlingRights {
    bool whiteKingSide = false;
    bool whiteQueenSide = false;
    bool blackKingSide = false;
    bool blackQueenSide = false;
};

// 默认是供测试摆子的空盘。正式开局用 initialPosition()。
struct Position {
    Board board;
    Color turn = Color::White;
    CastlingRights castling;
    Square enPassantTarget{-1, -1}; // inside() 为 false 表示无过路目标
    int halfmoveClock = 0;         // 上一次兵动或吃子之后的半回合数
    int fullmoveNumber = 1;        // 每次黑方走完后加一
};

Position initialPosition();
