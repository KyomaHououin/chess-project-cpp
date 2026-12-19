#pragma once

// 三人共用的数据类型。坐标始终从白方视角定义，界面翻转不改变数据。
enum class Color { White, Black };

inline Color other(Color color) {
    return color == Color::White ? Color::Black : Color::White;
}

// 保留教学工程已有枚举的顺序，补齐另外三种棋子。
enum class Kind { None, King, Rook, Pawn, Queen, Bishop, Knight };

// Check 表示轮到走棋的一方被将，仍可以应将。
enum class GameStatus { Playing, Check, WhiteWin, BlackWin, Draw };

struct Square {
    int file;  // a 到 h 对应 0 到 7
    int rank;  // 1 到 8 对应 0 到 7

    // 默认值表示未选中。e2 = {4, 1}，数组下标是 cells[1][4]。
    Square() : file(-1), rank(-1) {}
    Square(int f, int r) : file(f), rank(r) {}

    bool inside() const {
        return file >= 0 && file < 8 && rank >= 0 && rank < 8;
    }

    bool operator==(Square rhs) const {
        return file == rhs.file && rank == rhs.rank;
    }
    bool operator!=(Square rhs) const { return !(*this == rhs); }
};

struct Piece {
    Kind kind;
    Color color;  // 空格的颜色无实际意义，先检查 empty()。

    Piece(Kind k = Kind::None, Color c = Color::White)
        : kind(k), color(c) {}

    bool empty() const { return kind == Kind::None; }

    bool operator==(const Piece& rhs) const {
        return kind == rhs.kind && (empty() || color == rhs.color);
    }
    bool operator!=(const Piece& rhs) const { return !(*this == rhs); }
};

struct Move {
    Square from;
    Square to;
    Kind promotion;  // 普通步为 None。升变只能选择 Queen、Rook、Bishop、Knight。

    Move() : from(), to(), promotion(Kind::None) {}
    Move(Square start, Square end, Kind choice = Kind::None)
        : from(start), to(end), promotion(choice) {}

    bool operator==(const Move& rhs) const {
        return from == rhs.from && to == rhs.to && promotion == rhs.promotion;
    }
    bool operator!=(const Move& rhs) const { return !(*this == rhs); }
};
