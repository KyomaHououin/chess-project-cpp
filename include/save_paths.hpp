#pragma once
#include <string>

namespace saves {
// 只接受存档名，不能通过名字指定任意文件路径。空名代表默认存档。
std::string path(const std::string& slot);
bool ensureDirectory();
}
