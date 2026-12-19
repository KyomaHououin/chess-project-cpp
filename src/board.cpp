#include "board.hpp"
#include <stdexcept>

Position initialPosition() {
    const Kind backRank[8] = {
        Kind::Rook, Kind::Knight, Kind::Bishop, Kind::Queen,
        Kind::King, Kind::Bishop, Kind::Knight, Kind::Rook
    };
    Position p;
    for (int file = 0; file < 8; ++file) {
        p.board.put({file, 0}, {backRank[file], Color::White});
        p.board.put({file, 1}, {Kind::Pawn, Color::White});
        p.board.put({file, 6}, {Kind::Pawn, Color::Black});
        p.board.put({file, 7}, {backRank[file], Color::Black});
    }
    p.castling.whiteKingSide = p.castling.whiteQueenSide = true;
    p.castling.blackKingSide = p.castling.blackQueenSide = true;
    return p;
}

Piece Board::at(Square s) const {
    if (!s.inside()) throw std::out_of_range("board.at");
    return cells[s.rank][s.file];
}
void Board::put(Square s, Piece p) {
    if (!s.inside()) throw std::out_of_range("board.put");
    cells[s.rank][s.file] = p;
}

static int sign(int n) { return (n > 0) - (n < 0); }

bool Board::clearPath(Square a, Square b) const {
    if (!a.inside() || !b.inside() || a == b) return false;
    int dx = b.file - a.file, dy = b.rank - a.rank;
    // 这里只允许直线或对角线，防止步进永远走不到终点
    if (dx && dy && dx != dy && dx != -dy) return false;
    int sx = sign(dx), sy = sign(dy);
    Square s{a.file + sx, a.rank + sy};
    while (!(s == b)) {
        if (!at(s).empty()) return false;
        s.file += sx;
        s.rank += sy;
    }
    return true; // 没查终点，它可能是可以吃掉的敌子
}

Square Board::kingOf(Color side) const {
    for (int r = 0; r < 8; ++r)
        for (int f = 0; f < 8; ++f) {
            Piece p = cells[r][f];
            if (p.kind == Kind::King && p.color == side) return {f,r};
        }
    throw std::logic_error("missing king");
}
