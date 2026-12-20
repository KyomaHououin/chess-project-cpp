#pragma once
#include "game.hpp"
#include <random>

// 只选一步，不修改 game。无棋可走或终局时返回 false。
bool chooseCpuMove(const Game& game, Move& out, std::mt19937& rng);
