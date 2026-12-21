# C++ 国际象棋

一个支持终端与 Windows 图形窗口的国际象棋程序。两种入口共用棋规、存档和人机模块，提供本地双人、人机对战、完整的走子与对局状态判定，以及可回放的文本存档。

## 功能概览

- **完整走子规则**：六种棋子的移动、吃子、路径阻挡、将军、应将、将死、逼和。
- **特殊走法**：王车易位（含易位权与路线上受攻击检查）、吃过路兵、兵升变（`q`/`r`/`b`/`n`）。
- **和棋与终局**：三次重复局面判和、连续 100 个半回合无兵动或吃子判和；将死优先于和棋。**未实现子力不足判和**。
- **两种界面**：终端命令行版 `chess.exe` 与 Windows GDI+ 图形版 `chess-gui.exe`，共享同一套 `Game`/`Rules`/`CPU` 接口。
- **人机模式**：玩家执白，电脑枚举全部合法走法后随机选择一步。当前为入门级随机策略，不含子力评估或搜索。
- **存档系统**：`CHESS_V1` 文本格式，保存起始局面、易位权、过路兵目标、计数器和逐行棋谱；读档时在临时对局中完整重放验证。

## 面向对象设计

项目没有为了凑字数而堆砌语法，但核心模块自然用到了以下 C++ 机制：

- **封装**：`Board` 用私有 `cells[8][8]` 保存棋盘，只通过 `at`/`put` 访问并在越界时抛出 `std::out_of_range`；`Game` 对外只暴露走棋、查询、存档等接口，内部状态（局面、规则对象、棋谱、历史）保持私有。
- **继承与多态**：`PieceRule` 是抽象基类，定义纯虚函数 `attacks`（以及走法生成接口），六个派生类 `PawnRule`、`KnightRule`、`BishopRule`、`RookRule`、`QueenRule`、`KingRule` 各自重写；`ruleFor` 用函数内 `static` 单例返回 `const PieceRule&`，`Rules` 通过基类引用分发，不写按棋子类型分支的 `switch`。
- **虚析构**：`PieceRule` 提供 `virtual ~PieceRule() = default;`，保证通过基类指针/引用管理派生对象时析构正确；测试辅助结构 `TestFile` 也利用析构函数在离开作用域时清理临时文件。
- **构造与初始化**：`Square` 提供默认构造和 `(file, rank)` 构造，`Piece`、`Move` 的构造函数带默认参数；`Game` 提供 `explicit Game(const Position&)`，默认构造函数用初始化列表委托到初始局面；`Position`、`CastlingRights` 等使用类内成员默认初始化。
- **函数重载**：`Game::tryMove(Square, Square, Kind)` 与 `Game::tryMove(Move)`；`notation::text(Square)` 与 `notation::text(const Move&)`。
- **运算符重载**：`Square`、`Piece`、`Move` 重载 `==`/`!=`，使 `std::find` 等标准算法可以直接按值比较坐标和棋子。
- **拷贝与 RAII**：裁判在 `Position` 副本（`Position trial = curr;`）上试走，失败不会污染真实局面；读档失败用临时 `Game` + 移动赋值保证强异常安全；`std::ifstream`/`std::ofstream` 在作用域结束时自动关闭，测试辅助结构 `TestFile` 的析构函数会自动删除临时存档文件。

## 构建与运行

### 终端版

在项目根目录执行：

```powershell
.\build.cmd          # 编译并运行全部测试
.\build.cmd build    # 只编译 chess.exe 和 test_chess.exe
.\build.cmd run      # 编译后直接启动终端版
.\build\chess.exe    # 运行已编译的终端版
```

`build.cmd` 使用 MinGW-w64 `g++`，编译参数包含 `-std=c++11 -Wall -Wextra -pedantic -O2 -static`。如果 `g++` 不在 PATH 中，请先配置 MinGW 环境。

也可用下列 PowerShell 命令手动编译并测试。

```
New-Item -ItemType Directory -Force build | Out-Null
$core = "src/board.cpp","src/pieces.cpp","src/rules.cpp","src/game.cpp","src/save.cpp","src/console.cpp","src/cpu.cpp"
g++ -std=c++11 -O2 -static -Iinclude @core src/main.cpp -o build/chess.exe
g++ -std=c++11 -O2 -static -Iinclude @core tests/test_main.cpp -o build/test_chess.exe
.\build\test_chess.exe
.\tests\test_restart.cmd
```

### Windows 图形版

双击 `play-gui.cmd`，或在根目录执行 `.\play-gui.cmd`。`.\play-gui.cmd compile` 只编译图形版，产物为 `build\chess-gui.exe`。程序使用 Windows 自带 GDI+，不依赖外部图片或棋力引擎。

图形版操作：点击起点再点击终点，或直接拖动棋子；圆点表示可走空格，圆环表示可吃棋子；右键或 Esc 取消选择。兵到底线时弹出升变选择；滚轮可查看较早棋谱。图形版存档为当前工作目录下的 `chess_gui.sav`，终端版可用 `load gui` / `save gui` 与图形版交换棋局。

## 终端命令

启动后先选择模式：输入 `1` 为本地双人，输入 `2` 为人机（玩家执白）。大写棋子为白方，小写为黑方。

| 命令 | 说明 |
|---|---|
| `help`、`board` | 查看帮助 / 重新显示棋盘 |
| `moves e2` 或 `e2` | 查询当前走棋方在该格棋子的所有合法落点 |
| `e2e4`、`e2 e4`、`move e2 e4` | 提交一步走棋 |
| `a7a8q` | 兵升变，末尾 `q` 后、`r` 车、`b` 象、`n` 马 |
| `history` | 查看已接受的全部棋步 |
| `save [名称]`、`load [名称]` | 存档 / 读档。无名称时使用 `chess.sav`；自定义名称生成 `chess_<名称>.sav`，限 1–32 位英文字母、数字、下划线或短横线 |
| `new`、`quit` | 重新开始 / 退出。不会自动保存，同名存档会被覆盖 |

非法走法会被拒绝并保持原局面；对局已经结束后不能再走棋，需要 `new` 重开。

## 边界情况演示脚本（本地双人）

为便于课堂展示和验收，仓库提供了四个可复现的边界场景输入文件，全部自动选择**本地双人模式**并逐步喂入命令，每个回合之间可以看清棋盘变化：

| 场景 | 覆盖内容 | 看点 |
|---|---|---|
| `castling` | 王车易位 | 先尝试 `e1g1` 被拒（路线未清空），随后白方短易位 `e1g1`、黑方短易位 `e8g8` |
| `promotion` | 吃过路兵、兵升变 | 包含一次吃过路兵；无升变后缀的 `g7h8` 被提示补充 `q/r/b/n`，`g7h8q` 升变为后并吃掉黑车 |
| `check` | 将军、应将 | 黑方被将军时忽略将军的走法被拒绝，随后挡将、再将军、吃后解将 |
| `checkmate` | 将死与终局锁定 | 愚人杀四步将死黑方，之后继续输入走法会被拒绝并提示已结束 |

运行方式（需要本机有 `python`，项目自带的 `tests/run_demo.py` 只使用标准库）：

```powershell
tests\demo.cmd                 # 显示菜单，选择 1–4 或 all
tests\demo.cmd all 900         # 依次运行四个场景，每步间隔 900 毫秒
tests\demo.cmd check 600       # 只运行将军场景，每步 600 毫秒
tests\demo.cmd castling 0      # 不等待，适合快速回归
```

`tests\demo.cmd` 在缺少 `build\chess.exe` 时会先调用 `build.cmd build`。如果不需要逐步停顿，也可以直接用输入重定向：

```powershell
.\build\chess.exe < tests\demos\promotion.txt
```

输入文件在 `tests\demos\` 下，第一行固定为 `1`（选择双人模式），之后每行一条终端命令。修改这些 txt 即可新增演示脚本，无需改动程序。

## 测试

`build.cmd` 默认执行完整测试，当前共 **27 组 C++ 测试 + 2 组跨进程存读档测试**：

- `tests/test_main.cpp`：测试入口。01–14 覆盖对局、终端交互和基础存读档；15–24 覆盖规则与异常边界；25–26 调用 A 的测试；27 检查第 100 个半回合将死。
- `tests/test_a.hpp`、`tests/test_a_integration.hpp`：棋盘、六种棋子、攻击格、接口集成以及标准开局前四层走法计数。
- `tests/test_restart.cmd`：实际退出并重新启动 `chess.exe`，验证读档后的特殊走法和终局锁定。

也可以手动编译并运行：

```powershell
New-Item -ItemType Directory -Force build | Out-Null
$core = "src/board.cpp","src/pieces.cpp","src/rules.cpp","src/game.cpp","src/save.cpp","src/console.cpp","src/cpu.cpp"
g++ -std=c++11 -O2 -static -Iinclude @core src/main.cpp -o build/chess.exe
g++ -std=c++11 -O2 -static -Iinclude @core tests/test_main.cpp -o build/test_chess.exe
.\build\test_chess.exe
.\tests\test_restart.cmd
```

## 项目结构

| 路径 | 职责 |
|---|---|
| `include/types.hpp` | 团队共用类型：颜色、坐标 `Square`、棋子 `Piece`、走法 `Move`、对局状态 |
| `include/board.hpp`、`src/board.cpp` | A：棋盘封装、初始局面、路径检查 |
| `include/pieces.hpp`、`src/pieces.cpp` | A：`PieceRule` 抽象基类与六种棋子的派生规则类 |
| `include/rules.hpp`、`src/rules.cpp` | B：裁判。试走、王安全、特殊走法、合法走法枚举、将军/将死/逼和判定 |
| `include/cpu.hpp`、`src/cpu.cpp` | B：电脑走法选择。当前枚举全部合法走法并用 `std::mt19937` 随机选一步 |
| `include/game.hpp`、`src/game.cpp` | C：对局控制。持有局面、裁判、棋谱与历史局面，处理重开、终局锁定、三次重复 |
| `src/save.cpp` | C：`CHESS_V1` 文本存档读写与完整重放验证 |
| `include/console.hpp`、`src/console.cpp` | C：终端交互循环、命令解析、模式选择、人机回合调度 |
| `include/notation.hpp` | 统一坐标/棋子/走法的文本记法 |
| `include/gui.hpp`、`src/gui.cpp` | C：GDI+ 图形界面，复用 `Game` 与 `cpu` 接口 |
| `src/main.cpp` | 程序入口，默认终端版，定义 `CHESS_GUI` 时启动图形版 |
| `tests/demo.cmd`、`tests/run_demo.py`、`tests/demos/*.txt` | 边界场景逐步演示脚本与输入文件 |
| `build.cmd`、`play-gui.cmd` | 构建和启动脚本 |

一次走棋从界面进入 `Game::tryMove(from, to, promotion)`，检查终局后调用 `tryMove(Move)`。裁判在局面副本上试走并验证己方王是否安全，成功后才换边并由 `Game` 记录棋谱和历史局面；失败时原局面保持不变。

## 已知限制与后续计划

- **子力不足判和尚未实现**：目前只支持三次重复局面判和与 100 个半回合规则判和，单王对单王等子力不足局面不会自动判和。
- **电脑棋力有限**：`chooseCpuMove` 只做合法走法枚举 + 随机选择，不会评估吃子收益、将军威胁或位置好坏。后续计划加入基于子力价值的贪心评估，再进一步接入 Stockfish 等外部引擎提高难度。
- **复盘与悔棋**：当前可以 `history` 查看棋谱，但没有逐步回退（悔棋）和图形化复盘分析功能，计划后续补充。
- **AI 使用说明**：项目整体框架和部分样板代码由 AI 辅助搭建，各成员负责实现自己模块的核心功能，并用 AI 做代码审查与边界 bug 验收；展示 PPT 的视觉排版也使用 AI 辅助完成，技术内容与演示结果均经实际编译运行验证。

更详细的测试记录与 AI 协作过程见 [C_TESTS.md](C_TESTS.md)。