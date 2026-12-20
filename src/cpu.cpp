#include "cpu.hpp"

bool chooseCpuMove(const Game& game, Move& out, std::mt19937& rng) {
    // 终局无棋可走；Check 状态仍需应将，不能提前排除。
    GameStatus status = game.getStatus();
    if (status != GameStatus::Playing && status != GameStatus::Check)
    {
        return false;
    }
    // 在副本语义下枚举当前局面的全部合法着法，不修改 game。
    const Position& curr = game.position();
    Rules rules;
    std::vector<Move> moves = rules.legalMoves(curr);
    if (moves.empty())
    {
        return false;
    }

    // 随机生成下标
    std::uniform_int_distribution<std::size_t> dist(0,moves.size()-1);
    std::size_t index = dist(rng);
    out = moves[index];
    return true;
}