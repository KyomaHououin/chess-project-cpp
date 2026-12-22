#include "game.hpp"
#include "save_paths.hpp"
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif
#include <cerrno>
#include "notation.hpp"
#include <fstream>
#include <limits>
#include <utility>

std::string saves::path(const std::string& slot) {
    if (slot.size() > 32 || slot.find_first_not_of(
            "abcdefghijklmnopqrstuvwxyz0123456789_-") != std::string::npos) return {};
    return slot.empty() ? "saves/chess.sav" : "saves/chess_" + slot + ".sav";
}

bool saves::ensureDirectory() {
#ifdef _WIN32
    return _mkdir("saves") == 0 || errno == EEXIST;
#else
    return mkdir("saves", 0755) == 0 || errno == EEXIST;
#endif
}

namespace {
// 限制损坏文件中的步数，给重放时递增的计数器留下空间。
const int maxPlies = 20000;

void writeStart(std::ostream& out, const Position& p) {
    for (int r = 7; r >= 0; --r) {
        for (int f = 0; f < 8; ++f) out << notation::symbol(p.board.at({f,r}));
        out << '\n';
    }
    const CastlingRights& c = p.castling;
    out << (p.turn == Color::White ? "w " : "b ")
        << c.whiteKingSide << c.whiteQueenSide << c.blackKingSide << c.blackQueenSide
        << ' ' << p.enPassantTarget.file << ' ' << p.enPassantTarget.rank
        << ' ' << p.halfmoveClock << ' ' << p.fullmoveNumber << '\n';
}

bool validRights(const Position& p, Color side, bool kingSide, bool queenSide) {
    const int r = side == Color::White ? 0 : 7;
    if ((kingSide || queenSide) && p.board.at({4,r}) != Piece(Kind::King, side))
        return false;
    return (!kingSide || p.board.at({7,r}) == Piece(Kind::Rook, side))
        && (!queenSide || p.board.at({0,r}) == Piece(Kind::Rook, side));
}

bool readStart(std::istream& in, Position& p, const Rules& rules) {
    int whiteKings = 0, blackKings = 0;
    for (int r = 7; r >= 0; --r) {
        std::string row;
        if (!(in >> row) || row.size() != 8) return false;
        for (int f = 0; f < 8; ++f) {
            if (row[f] == '.') continue;
            const Kind k = notation::kind(row[f]);
            if (k == Kind::None || (k == Kind::Pawn && (r == 0 || r == 7))) return false;
            const Color side = row[f] == notation::lower(row[f]) ? Color::Black : Color::White;
            if (k == Kind::King) {
                if (side == Color::White) ++whiteKings;
                else ++blackKings;
            }
            p.board.put({f,r}, {k,side});
        }
    }
    if (whiteKings != 1 || blackKings != 1) return false;

    std::string turn, rights;
    Square& ep = p.enPassantTarget;
    if (!(in >> turn >> rights >> ep.file >> ep.rank >> p.halfmoveClock >> p.fullmoveNumber))
        return false;
    const int limit = std::numeric_limits<int>::max() - maxPlies;
    if (p.halfmoveClock < 0 || p.fullmoveNumber < 1 || p.halfmoveClock > limit
            || p.fullmoveNumber > limit || (turn != "w" && turn != "b")) return false;
    p.turn = turn == "w" ? Color::White : Color::Black;
    if (rights.size() != 4 || rights.find_first_not_of("01") != std::string::npos)
        return false;
    CastlingRights& c = p.castling;
    c.whiteKingSide = rights[0] == '1';
    c.whiteQueenSide = rights[1] == '1';
    c.blackKingSide = rights[2] == '1';
    c.blackQueenSide = rights[3] == '1';
    if (!validRights(p, Color::White, c.whiteKingSide, c.whiteQueenSide)
            || !validRights(p, Color::Black, c.blackKingSide, c.blackQueenSide)) return false;
    if (ep != Square{}) {
        const int step = p.turn == Color::White ? 1 : -1;
        if (!ep.inside() || ep.rank != (step == 1 ? 5 : 2) || !p.board.at(ep).empty()
                || !p.board.at({ep.file, ep.rank + step}).empty()
                || p.board.at({ep.file, ep.rank - step}) != Piece(Kind::Pawn, other(p.turn))
                || p.halfmoveClock != 0) return false;
    }
    // 上一步刚走完的一方不能把自己的王留在将军中。
    return !rules.isInCheck(p.board, other(p.turn));
}
} // namespace

bool Game::save(const std::string& filename) const {
    if (history.size() > maxPlies) return false;
    std::ofstream out(filename);
    if (!out) return false;
    out << "CHESS_V1\n";
    // 保存这盘棋真正的起点，支持从测试摆盘开局。
    writeStart(out, previous.empty() ? current : previous.front());
    out << history.size() << '\n';
    for (const Move& move : history) out << notation::text(move) << '\n';
    out.close();
    return !out.fail();
}

bool Game::load(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary | std::ios::ate);
    if (!in || in.tellg() > 1024 * 1024) return false;
    in.seekg(0);
    Position start;
    std::string version;
    int count;
    if (!(in >> version) || version != "CHESS_V1" || !readStart(in, start, rules)
            || !(in >> count) || count < 0 || count > maxPlies) return false;

    // 在临时对局中逐步检查，包括终局后多走的步。任何一步出错都保留原局。
    Game restored(start);
    for (int i = 0; i < count; ++i) {
        std::string token;
        Move move;
        if (!(in >> token) || !notation::parseMove(token, move)
                || !restored.tryMove(move.from, move.to, move.promotion)) return false;
    }
    std::string extra;
    if ((in >> extra) || in.bad() || !in.eof()) return false;
    *this = std::move(restored);
    return true;
}
