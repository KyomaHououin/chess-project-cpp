# C++ 国际象棋

支持终端和 Windows 图形窗口，两种入口共用棋规、存档和人机模块。可选本地双人或人机对战。人机模式下玩家执白，电脑从合法走法中随机选一步。

## Windows 图形版

在项目根目录双击 `play-gui.cmd`，或在 PowerShell 中运行 `.\play-gui.cmd`。脚本使用 MinGW-w64 g++ 和 Windows 自带的 GDI+，不需要下载图片或安装棋力引擎。首次编译后可直接运行 `.\build\chess-gui.exe`。`.\play-gui.cmd compile` 只编译。

- 点击起点再点击目标格，或直接拖动棋子。圆点代表可走的空格，圆环代表可吃的棋子。右键或 Esc 取消选择。
- 兵到达底线时点选后、车、象或马。翻转棋盘只改变视角。滚动鼠标滚轮查看较早的棋谱。
- 默认本地双人。切换模式会开启新局。读取棋局沿用当前模式，若轮到电脑则自动走一步。
- 图形版使用当前工作目录下的 `chess_gui.sav`。从同一目录启动终端版后，`load gui` 可接续图形版，`save gui` 可向图形版传递棋局。双击 exe 时工作目录可能不同，建议统一从项目根目录启动。

## 终端版与测试

在项目根目录运行 `.\build\chess.exe`。编译需要将 g++ 加入 PATH。运行 `.\build.cmd` 会编译游戏与测试，并依次执行两类测试（`build`、`run`、`test` 可指定只编译、直接游玩或完整测试）。也可用下列 PowerShell 命令手动编译并测试。

```powershell
New-Item -ItemType Directory -Force build | Out-Null
$core = "src/board.cpp","src/pieces.cpp","src/rules.cpp","src/game.cpp","src/save.cpp","src/console.cpp","src/cpu.cpp"
g++ -std=c++11 -O2 -static -Iinclude @core src/main.cpp -o build/chess.exe
g++ -std=c++11 -O2 -static -Iinclude @core tests/test_main.cpp -o build/test_chess.exe
.\build\test_chess.exe
.\tests\test_restart.cmd
```

测试包含 27 组 C++ 测试和 2 组跨进程存读档测试。请保留断言。

## 第一次终端对局

启动或输入 `new` 后，输入 `1` 选择双人，或 `2` 选择人机。大写代表白棋，小写代表黑棋。以下示例先选双人模式。

在游戏的 `>` 提示符后逐行输入下面的命令。第一步查询应显示 `e3 e4`。尝试 `e2e5` 会被拒绝，白方仍然可以继续走 `e2e4`。

```text
moves e2
e2e5
e2e4
e7e5
save demo
quit
```

从同一个目录再次运行程序，选择双人模式，输入 `load demo`、`history`，应看到两步有效棋谱，接着可以走 `g1f3`。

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
| `src/main.cpp` | 默认启动终端，加 -DCHESS_GUI 时启动图形版 |
| `include/console.hpp`、`src/console.cpp` | runConsole 显示棋盘、解释命令、反馈结果。测试时可用字符串代替键盘输入 |
| `include/notation.hpp` | 统一转换棋子、坐标和走法，界面和存档都用同一套记法 |
| `include/game.hpp`、`src/game.cpp` | Game 持有局面、裁判、棋谱和历史局面。查询落点、重置游戏、禁止终局后走棋、判断三次重复 |
| `src/save.cpp` | 把起始局面和棋谱保存为文本。在临时 Game 中验证并重放，全部成功后才替换当前游戏 |
| `tests/test_main.cpp` | 测试入口。01–14 测对局、交互和基本存读档，15–24 测规则和异常边界，25–26 调用 A 的测试，27 测第 100 个半回合将死 |
| `tests/test_a.hpp`、`tests/test_a_integration.hpp` | 棋盘、六种棋子、攻击格、接口以及标准开局前四层走法计数 |
| `tests/test_restart.cmd` | 28–29 实际退出再启动游戏，验证存档后的特殊走法和终局锁定 |
| `build.cmd` | 编译游戏和测试，依次执行两类测试 |

一次走棋从 `runConsole` 进入 `Game::tryMove(from, to, promotion)`。它检查终局后，调用已有的 `tryMove(Move)`。裁判在副本上试走并负责换边。Game 仅在成功时记录历史并采用新局面。图形版的 src/gui.cpp 通过同一个 Game 接口走棋，双方共用 src/cpu.cpp 选择电脑走法。

本版在第三次出现相同局面时自动判和，比较棋子、走方、易位权和实际可用的过路兵机会。支持将军、将死、逼和、升变、易位和吃过路兵。连续 100 个半回合无兵动或吃子时自动判和，将死优先。未实现子力不足自动判和。

存档以 `CHESS_V1` 开头，接下来是从第八行到第一行的起始棋盘、走方、四项易位权、过路兵目标坐标、两个计数器、棋步数和逐行棋谱。支持以合法自定义局面开局。读档文件上限 1 MiB，棋谱上限 20000 步。

测试结果和 AI 协助记录见 [C_TESTS.md](C_TESTS.md)。
