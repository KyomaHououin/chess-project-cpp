# Chess · C++ 国际象棋

**In active development · 项目仍在持续开发中**　[Roadmap · 后续计划](#roadmap--后续计划)

Play a local game on Windows in a terminal or a graphical window. Both interfaces use the same rules and save files. Play against a friend or a computer that chooses a random legal move.

在同一台电脑上双人对弈，或执白挑战电脑。终端与图形窗口共用棋规和存档，可以在一个界面保存，换到另一个界面继续。两个界面都使用中文。

## Team contributions · 团队分工

| 姓名与学号 | GitHub | 时区 | 负责模块 | 关键文件 | 具体分工与设计 |
| --- | --- | --- | --- | --- | --- |
| **叶帝延**<br>2510055 | [@DiYanYe](https://github.com/DiYanYe) | UTC+8 | A · 棋盘与棋子 | [Board](src/board.cpp) · [PieceRule](include/pieces.hpp) · [六种棋子](src/pieces.cpp) | 封装棋盘，检查移动路径，通过虚函数实现六种棋子的移动与攻击规则，验证开局走法计数。 |
| **邹光磊**<br>2510074 | [@KyomaHououin](https://github.com/KyomaHououin) | UTC+8 | B · 规则裁判与人机对战 | [Rules](src/rules.cpp) · [CPU](src/cpu.cpp) | 在局面副本上试走，检查王的安全，处理特殊走法和终局判定。让电脑从合法走法中随机选步，由 Game 提交。 |
| **赵振崴**<br>2510067 | [@zzw001890](https://github.com/zzw001890) | UTC+8 | C · 对局控制、存档与测试 | [Game](src/game.cpp) · [存档](src/save.cpp) · [终端](src/console.cpp) · [测试](tests/test_main.cpp) | 处理终端命令，更新局面与棋谱，组织自动化测试。读档时先在临时对局重放棋谱，验证通过后再替换当前局面。 |
| **AI 使用声明** | — | — | 公共数据类型与图形界面 | [types.hpp](include/types.hpp) · [gui.hpp](include/gui.hpp) · [gui.cpp](src/gui.cpp) | OpenAI Codex 完成了公共数据类型的定义和 Windows 图形界面的实现，包括棋盘绘制、鼠标交互和棋谱展示。 |

<img src="docs/board.png" width="760" alt="白黑双方分别走出 e4 和 e5 后，白方选中 g1 的马，棋盘标出三个合法落点">

## Quick start · 快速开始

On Windows, add MinGW-w64 `g++` to PATH and run these commands in PowerShell. The GUI uses Windows GDI+. Only the optional paced demos need Python 3.

在 Windows 上安装支持 C++11 的 MinGW-w64，将 `g++` 加入 PATH。图形版使用系统自带的 GDI+。编译、对局和自动测试均可离线完成。

```powershell
git clone https://github.com/KyomaHououin/chess-project-cpp.git
cd chess-project-cpp
.\build.cmd test
.\play-gui.cmd
```

| Command | What it does | 用途 |
| --- | --- | --- |
| `.\build.cmd test` | Build and run all checks | 编译终端版和测试，运行 27 组 C++ 测试与 2 组重启测试 |
| `.\build.cmd build` | Build the console game | 只编译终端版 |
| `.\build.cmd run` | Start a console game | 编译并启动终端版 |
| `.\play-gui.cmd` | Start the GUI | 编译并打开图形窗口，加 `compile` 只编译 |
| `.\tests\demo.cmd all 900` | Play four scripted examples | 每条命令间隔 900 毫秒，需要 Python 3 |

**直接运行**　编译后可双击 `build/chess-gui.exe` 或 `build/chess.exe`。在终端输入 `1` 选择双人，输入 `2` 选择人机。电脑执黑，从全部合法走法中随机选一步。

**图形操作**　点击起点和终点，或拖动棋子。圆点表示可走的空格，圆环表示可吃的棋子。右键或 Esc 取消选择。兵到达底线后点选升变棋子。滚动鼠标滚轮查看棋谱，翻转棋盘只改变视角。

## Save and resume · 重启后吃过路兵

Black has just played d7–d5. Save the position and quit. After you restart, White can still capture on d6. This example uses the same moves as [restart test 28](tests/test_restart.cmd).

下面用一盘棋验证存档能否保留只在下一步有效的吃过路兵机会。示例会覆盖同名的 `stage` 存档。

**第一次启动**　在终端选择双人模式，依次输入以下内容。黑兵最后一步从 d7 走到 d5。

```text
1
e2e4
a7a6
e4e5
d7d5
save stage
quit
```

**再次启动**　运行 `.\build\chess.exe`，输入以下内容。

```text
1
load stage
moves e5
e5d6
history
```

`moves e5` 应列出 d6。执行 `e5d6` 后，白兵落在 d6，d5 的黑兵消失，棋谱第 5 步为 `e5d6`。若想改用图形版继续，输入 `save gui`，再在图形版点击“读取棋局”。

### Save files · 存档位置

Both programs in `build/` use the project's `saves/` directory regardless of where you launch them. Saves are local and excluded from Git.

首次保存时自动创建 `saves/`。旧版用户可把项目根目录或 `build/` 中的个人 `.sav` 文件移入该目录，保留文件名。若有同名存档，请先备份。

| 操作 | 文件 |
| --- | --- |
| `save` / `load` | `saves/chess.sav` |
| `save stage` / `load stage` | `saves/chess_stage.sav` |
| 图形版保存或读取，终端 `save gui` / `load gui` | `saves/chess_gui.sav` |

名称限 1–32 个英文字母、数字、下划线或短横线，忽略大小写。终端同名保存会覆盖旧文件，退出时不会自动保存。存档保留局面和棋谱，读取时沿用当前对战模式。

## Console commands · 终端速查

| 输入 | 作用 |
| --- | --- |
| `help`、`board`、`history` | 查看帮助、棋盘或棋谱。大写代表白棋，小写代表黑棋 |
| `moves e2` 或 `e2` | 查询合法落点。开局可走 e3、e4 |
| `e2e4`、`e2 e4`、`move e2 e4` | 提交走法。非法走法不会换边或记入棋谱 |
| `e1g1`、`e1c1` | 满足易位条件时，白方短易位或长易位 |
| `a7a8q` | 兵升变。末尾用 `q` 后、`r` 车、`b` 象、`n` 马 |
| `new`、`quit` | 重开并选择模式、退出 |

## Design · 程序设计

**共享接口**　[终端](src/console.cpp)和[图形窗口](src/gui.cpp)共用[数据类型](include/types.hpp)、[棋谱记法](include/notation.hpp)和[存档命名规则](include/save_paths.hpp)。两个界面都通过 `Game::tryMove` 提交走法，由[程序入口](src/main.cpp)选择启动界面。

**规则范围**　支持将军、将死、逼和、王车易位、吃过路兵和四种升变。第三次出现相同局面，或连续 100 个半回合没有兵动或吃子时自动判和，最后一步将死优先。尚未实现子力不足自动判和、悔棋和棋力搜索。

**存档格式**　`CHESS_V1` 文本记录起始棋盘、走方、易位权、过路兵目标、计数器和逐步棋谱。读档上限为 1 MiB 和 20,000 个半回合。

## Roadmap · 后续计划

We plan to add automatic draws for insufficient material, improve computer play with a greedy strategy based on piece values, and later integrate Stockfish. We also plan to develop chess variants with new rules.

- **完善和棋判定**　增加子力不足自动判和，识别单王对单王、王和单象对单王等双方都无法将死对手的局面。
- **改进人机对战**　目前电脑从合法走法中随机选步。下一步将为棋子设置子力价值，用贪心算法比较每一步带来的即时子力收益，优先选择收益最大的走法。
- **接入 Stockfish**　后续计划引入 Stockfish 引擎，通过更深入的局面分析和走法搜索，为玩家提供更强的电脑对手。
- **开发趣味玩法**　在保留标准国际象棋模式的基础上，探索采用不同初始布局或特殊走子规则的变体。

## Tests and demos · 测试与演示

Run `.\build.cmd test` from the project root. The [test report](docs/TESTS.md) lists inputs, expected results, observed results and AI assistance.

- [测试入口](tests/test_main.cpp) 覆盖走棋、应将、终局、异常输入和损坏存档。测试捕获预期异常，并检查被拒绝的操作是否改变原局。
- [棋盘测试](tests/test_a.hpp) 和 [集成测试](tests/test_a_integration.hpp) 使用 `assert` 验证棋子规则与开局计数。前四层合法走法序列数依次为 **20、400、8,902、197,281**。编译测试时请保留断言。
- [重启测试](tests/test_restart.cmd) 使用独立的临时目录，验证吃过路兵与三次重复判和，不读取或覆盖玩家存档。

| 演示 | 看点 |
| --- | --- |
| [castling](tests/demos/castling.txt) | 开局立即易位被拒，清空路径后双方完成短易位 |
| [promotion](tests/demos/promotion.txt) | 吃过路兵后推进，比较 `g7h8` 与 `g7h8q` |
| [check](tests/demos/check.txt) | 忽略将军被拒，随后挡将、吃掉进攻的后 |
| [checkmate](tests/demos/checkmate.txt) | 黑后走到 h4 将死白王，终局后无法再落子 |

单独演示可运行 `.\tests\demo.cmd promotion 600`。没有 Python 时，先编译终端版，再用 PowerShell 直接输入演示文件。

```powershell
Get-Content .\tests\demos\promotion.txt | .\build\chess.exe
```
