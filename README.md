# C++ 国际象棋 · 本地命令行版

启动游戏和输入 `new` 后，输入 `1` 选择双人对战，或输入 `2` 选择人机对战（玩家执白，电脑执黑）。白方先走，大写代表白棋，小写代表黑棋。界面使用中文，命令使用英文字母。

## 运行与编译

在 Windows PowerShell 中进入项目根目录。如果已经编译好，直接运行 `.\build\chess.exe`。从源码编译需要将 g++ 加入 PATH。已在 Windows 的 MSYS2 UCRT64 g++ 16.2.0 上使用 C++11 测试。

| 在项目根目录运行 | 效果 |
|---|---|
| `.\build.cmd` | 编译游戏和测试，再执行测试 |
| `.\build.cmd build` | 仅编译游戏，生成 `build\chess.exe` |
| `.\build.cmd run` | 编译并启动游戏 |
| `.\build.cmd test` | 重新编译游戏和测试，执行 26 组 C++ 测试和 2 组跨进程测试 |
| `.\build\test_chess.exe` | 只重跑已编译的 26 组 C++ 测试 |
| `.\tests\test_restart.cmd` | 用已编译的游戏重跑 2 组跨进程存读档测试 |

编译前先保存并退出正在运行的同名程序，否则 Windows 可能阻止链接器覆盖它。整个流程可离线执行，不依赖 Git 历史、临时裁判或第三方测试框架。游戏与测试各有自己的 main，需分开链接。

完整运行通过时，控制台会先显示 `26/26 C++ test groups passed.`，再显示 `2/2 process restart tests passed.`。编译或测试失败时脚本返回非零退出码。跨进程测试使用独立的 `build/restart-*` 目录，成功后清理，失败时保留棋谱和日志。A 的测试使用断言，编译时请保留断言。

## 不使用构建脚本

在包含 `src` 和 `include` 的项目根目录运行下列 PowerShell 命令。输出文件名使用 `chess-manual.exe`，可与脚本生成的游戏并存。

```powershell
g++ -std=c++11 -O2 -static -Iinclude src/main.cpp src/board.cpp src/pieces.cpp src/rules.cpp src/game.cpp src/save.cpp src/console.cpp src/cpu.cpp -o chess-manual.exe
if ($LASTEXITCODE -eq 0) { .\chess-manual.exe }
```

`-Iinclude` 指定头文件目录，`-o` 指定输出文件。即使只玩双人模式，控制台也引用了 `src/cpu.cpp` 中的 `chooseCpuMove()`，因此需要一起编译。要单独编译 26 组 C++ 测试，将 `src/main.cpp` 换成 `tests/test_main.cpp`，将输出文件名换成 `test-manual.exe`，编译成功后运行 `.\test-manual.exe`。

## 第一次对局

输入 `1` 选择双人模式，再在游戏的 `>` 提示符后逐行输入下面的命令。第一步查询应显示 `e3 e4`。尝试 `e2e5` 会被拒绝，白方仍然可以继续走 `e2e4`。

```text
moves e2
e2e5
e2e4
e7e5
save demo
quit
```

从同一个目录再次运行程序，依次输入 `1`、`load demo`、`history`，应看到两步有效棋谱，接着可以走 `g1f3`。

| 命令 | 功能 |
|---|---|
| `help`、`board` | 查看命令或重新显示棋盘 |
| `moves e2` 或 `e2` | 查询当前走棋方的合法落点 |
| `e2e4`、`e2 e4` 或 `move e2 e4` | 提交一次走棋 |
| `a7a8q` | 兵升变。后、车、象、马依次用 q、r、b、n |
| `history` | 显示所有已接受的棋步，每方走一次计一步 |
| `save`、`load` | 保存或读取当前工作目录下的 `chess.sav` |
| `save demo`、`load demo` | 使用 `chess_demo.sav`。名称限 1 至 32 个英文字母、数字、下划线或短横线，忽略大小写 |
| `new`、`quit` | 重开或退出。不会自动保存，同名存档会被覆盖 |

## 文件与对接

| 文件 | 由谁调用，做什么 |
|---|---|
| `include/types.hpp` | 团队共用的颜色、坐标、棋子、走法和对局状态 |
| `include/board.hpp`、`src/board.cpp`、`include/pieces.hpp`、`src/pieces.cpp` | A 的棋盘、初始局面、路径检查和六种棋子的基础走法 |
| `include/rules.hpp`、`src/rules.cpp` | B 的裁判负责试走、王安全、特殊走法、合法步、将军、将死和逼和 |
| `src/main.cpp` | 建立一个 Game，连接键盘和屏幕，处理 Windows 控制台的中文输出 |
| `include/cpu.hpp`、`src/cpu.cpp` | 人机模式下从合法走法中随机选择一步 |
| `include/console.hpp`、`src/console.cpp` | runConsole 显示棋盘、解释命令、反馈结果。测试时可用字符串代替键盘输入 |
| `include/notation.hpp` | 统一转换棋子、坐标和走法，界面和存档都用同一套记法 |
| `include/game.hpp`、`src/game.cpp` | Game 持有局面、裁判、棋谱和历史局面。查询落点、重置游戏、禁止终局后走棋、判断三次重复 |
| `src/save.cpp` | 把起始局面和棋谱保存为文本。在临时 Game 中验证并重放，全部成功后才替换当前游戏 |
| `tests/test_main.cpp` | 测试入口。01–14 测对局、交互和基本存读档，15–24 测规则和异常边界，25–26 调用 A 的测试 |
| `tests/test_a.hpp`、`tests/test_a_integration.hpp` | 棋盘、六种棋子、攻击格、接口以及标准开局前四层走法计数 |
| `tests/test_restart.cmd` | 27–28 实际退出再启动游戏，验证存档后的特殊走法和终局锁定 |
| `build.cmd` | 编译游戏和测试，依次执行两类测试 |

一次走棋从 `runConsole` 进入 `Game::tryMove(from, to, promotion)`。它检查终局后，调用已有的 `tryMove(Move)`。裁判在副本上试走并负责换边。Game 仅在成功时记录历史并采用新局面。以后接入 GUI 可直接调用同一个 Game 接口。不要让 GUI 和命令行的两个 main 一起链接。

本版在第三次出现相同局面时自动判和，比较棋子、走方、易位权和实际可用的过路兵机会。支持将军、将死、逼和、升变、易位和吃过路兵。程序记录半回合计数，未实现五十回合规则或子力不足自动判和。

存档以 `CHESS_V1` 开头，接下来是从第八行到第一行的起始棋盘、走方、四项易位权、过路兵目标坐标、两个计数器、棋步数和逐行棋谱。支持以合法自定义局面开局。读档文件上限 1 MiB，棋谱上限 20000 步。

测试结果和 AI 协助记录见 [C_TESTS.md](C_TESTS.md)。
