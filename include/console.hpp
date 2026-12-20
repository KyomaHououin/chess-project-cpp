#pragma once
#include <iosfwd>

class Game;

// 实际运行接键盘和屏幕，测试时接字符串流。
void runConsole(Game& game, std::istream& in, std::ostream& out);
