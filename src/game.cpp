#include "game.hpp"
#include <algorithm>

namespace {
bool finished(GameStatus status) {
    return status == GameStatus::WhiteWin || status == GameStatus::BlackWin
        || status == GameStatus::Draw;
}

// 只有确实能合法吃过路兵时，这个目标格才会影响局面是否相同。
Square usableEnPassant(const Position& p, const Rules& rules) {
    const Square target = p.enPassantTarget;
    if (!target.inside()) return {};
    const int rank = target.rank + (p.turn == Color::White ? -1 : 1);
    for (int dx : {-1, 1}) {
        const Square from{target.file + dx, rank};
        if (!from.inside() || p.board.at(from) != Piece(Kind::Pawn, p.turn)) continue;
        Position next;
        if (rules.tryStep(p, {from, target}, next) == Result::Ok) return target;
    }
    return {};
}

bool samePosition(const Position& a, const Position& b, const Rules& rules) {
    const CastlingRights& x = a.castling;
    const CastlingRights& y = b.castling;
    if (a.turn != b.turn || x.whiteKingSide != y.whiteKingSide
        || x.whiteQueenSide != y.whiteQueenSide || x.blackKingSide != y.blackKingSide
        || x.blackQueenSide != y.blackQueenSide) return false;
    for (int r = 0; r < 8; ++r)
        for (int f = 0; f < 8; ++f)
            if (a.board.at({f,r}) != b.board.at({f,r})) return false;
    return usableEnPassant(a, rules) == usableEnPassant(b, rules);
}
} // namespace

Game::Game() : current(initialPosition()) {}

void Game::reset() {
    current = initialPosition();
    history.clear();
    previous.clear();
}

GameStatus Game::getStatus() const {
    const GameStatus status = rules.getStatus(current);
    if (finished(status)) return status;

    // 课程版自动判三次重复。兵动或吃子之前的局面不可能再出现。
    int occurrences = 1;
    for (std::size_t back = 2; back <= previous.size()
            && back <= static_cast<std::size_t>(current.halfmoveClock); back += 2) {
        if (samePosition(current, previous[previous.size() - back], rules)
                && ++occurrences == 3) return GameStatus::Draw;
    }
    return status;
}

std::vector<Square> Game::getLegalMoves(int file, int rank) const {
    std::vector<Square> targets;
    const Square from{file, rank};
    if (!from.inside()) return targets;
    const Piece piece = current.board.at(from);
    if (piece.empty() || piece.color != current.turn || finished(getStatus())) return targets;

    for (const Move& move : rules.legalMovesFrom(current, from)) {
        // 后、车、象、马四种升变只需要高亮一个终点。
        if (std::find(targets.begin(), targets.end(), move.to) == targets.end())
            targets.push_back(move.to);
    }
    return targets;
}

bool Game::tryMove(Square from, Square to, Kind promotion) {
    if (!from.inside() || !to.inside() || finished(getStatus())) return false;
    // 底层接口会更新局面、换边并记谱，只提交一次。
    return tryMove(Move{from, to, promotion}) == Result::Ok;
}
