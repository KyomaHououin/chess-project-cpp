#include "gui.hpp"
#include "console.hpp"
#include "game.hpp"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#include <string>

// 从项目根目录、快捷方式或双击 build 下的程序启动时，共用同一份 saves。
static bool useGameDirectory() {
    wchar_t path[32768];
    DWORD length = GetModuleFileNameW(nullptr, path, 32768);
    if (!length || length >= 32768) return false;
    std::wstring dir(path, length);
    dir.erase(dir.find_last_of(L'\\') + 1);
    if (dir.size() >= 7 && _wcsicmp(dir.c_str() + dir.size() - 7, L"\\build\\") == 0)
        dir += L"..";
    return SetCurrentDirectoryW(dir.c_str()) != 0;
}
#endif

int main() {
#ifdef _WIN32
    if (!useGameDirectory()) {
        std::cerr << "Cannot locate the game directory.\n";
        return 1;
    }
#endif
#ifdef CHESS_GUI
    return runGui();
#else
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
#endif
}
