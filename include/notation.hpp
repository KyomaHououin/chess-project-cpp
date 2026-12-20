#pragma once
#include "types.hpp"
#include <cctype>
#include <string>

// 命令行和存档共用同一种记法，比如 e2e4、a7a8q。
namespace notation {
inline char lower(char ch) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
}

inline char symbol(Piece piece) {
    char ch = '.';
    switch (piece.kind) {
        case Kind::King:   ch = 'K'; break;
        case Kind::Queen:  ch = 'Q'; break;
        case Kind::Rook:   ch = 'R'; break;
        case Kind::Bishop: ch = 'B'; break;
        case Kind::Knight: ch = 'N'; break;
        case Kind::Pawn:   ch = 'P'; break;
        case Kind::None:   break;
    }
    return piece.color == Color::White ? ch : lower(ch);
}

inline Kind kind(char ch) {
    switch (lower(ch)) {
        case 'k': return Kind::King;
        case 'q': return Kind::Queen;
        case 'r': return Kind::Rook;
        case 'b': return Kind::Bishop;
        case 'n': return Kind::Knight;
        case 'p': return Kind::Pawn;
        default:  return Kind::None;
    }
}

inline std::string text(Square square) {
    std::string s = "a1";
    s[0] += square.file;
    s[1] += square.rank;
    return s;
}

inline std::string text(const Move& move) {
    std::string s = text(move.from) + text(move.to);
    if (move.promotion != Kind::None) s += symbol({move.promotion, Color::Black});
    return s;
}

inline Square parseSquare(const std::string& s) {
    if (s.size() != 2) return {};
    return {lower(s[0]) - 'a', s[1] - '1'};
}

inline bool parseMove(const std::string& s, Move& move) {
    if (s.size() != 4 && s.size() != 5) return false;
    move = Move(parseSquare(s.substr(0, 2)), parseSquare(s.substr(2, 2)));
    if (!move.from.inside() || !move.to.inside()) return false;
    if (s.size() == 5) {
        move.promotion = kind(s[4]);
        if (move.promotion == Kind::None || move.promotion == Kind::King
                || move.promotion == Kind::Pawn) return false;
    }
    return true;
}
} // namespace notation
