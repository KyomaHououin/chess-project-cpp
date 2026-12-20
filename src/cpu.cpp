#include "cpu.hpp"

bool chooseCpuMove(const Game& game, Move& out, std::mt19937& rng) {
    // TODO 1 用 game.getStatus() 排除终局，Check 仍然需要走。
    GameStatus status = game.getStatus();
    if (status != GameStatus::Playing && status != GameStatus::Check)
    {
        return false;
    }
    // TODO 2 用 Rules::legalMoves 取得当前局面的完整 Move 列表。
    const Position& curr = game.position();
    // TODO 3 先检查空列表，再用 uniform_int_distribution 生成下标。
    Rules rules;
    std::vector<Move> moves = rules.legalMoves(curr);
    // TODO 4 把选中的整条 Move 赋给 out 并返回 true，不能在这里提交。
    if(moves.empty())
    {
        return false;
    }

    //生成随即下标
    std::uniform_int_distribution<std::size_t> dist(0,moves.size()-1);
    std::size_t index = dist(rng);
    out = moves[index];
    return true;
}