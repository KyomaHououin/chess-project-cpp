#ifdef CHESS_GUI
#include "gui.hpp"
int main() { return runGui(); }
#else
#include "console.hpp"
#include "game.hpp"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    const UINT original = GetConsoleOutputCP();
    if (original) SetConsoleOutputCP(CP_UTF8);
#endif
    Game game;
    runConsole(game, std::cin, std::cout);
#ifdef _WIN32
    if (original) SetConsoleOutputCP(original);
#endif
    return 0;
}
#endif
