# A 模块交接与验证

> 说明：本文是 A 模块交接阶段的记录。文末提到的“团队基线还没有 B 的 rules.cpp、使用教学版裁判验证”是当时状态；B 的正式裁判接入后的最终构建、测试结果与复测方法以 [C_TESTS.md](C_TESTS.md) 和 [README.md](README.md) 为准。

基于团队仓库 `a111689`。沿用 [types.hpp](include/types.hpp) 的枚举顺序、坐标和升变表示，以及 [game.hpp](include/game.hpp) 的查询、历史和落子接口。A 的代码不依赖图形库。

## 独立测试

在仓库根目录用 Windows PowerShell 执行。首次构建时先运行 `mkdir build`。

```powershell
g++ -std=c++11 -Wall -Wextra -pedantic -Iinclude src/board.cpp src/pieces.cpp tests/a/standalone.cpp -o build/test_a.exe
.\build\test_a.exe
```

通过时输出 `Board and six piece checks passed.`。保持断言开启。独立入口和团队的 `tests/test_main.cpp` 分开编译，避免重复定义 `main`。

## 对接约定

| 入口 | 行为 |
|---|---|
| `initialPosition()` | 返回标准新局。C 可用于 `Game()` 和 `reset()`，重开时由 C 清空历史。默认构造的 `Position` 是测试空盘，无易位权。 |
| `Board::at(s)`、`put(s,p)` | 坐标为 `{file,rank}`，a1 是 `{0,0}`。越界抛出 `std::out_of_range`。只在摆盘和试走副本上使用 `put`。 |
| `Board::clearPath(a,b)` | 只接受非零直线或对角线，检查中间格是否为空，起终点的阵营由 B 判断。 |
| `Board::kingOf(side)` | 返回王的位置。手摆裁判测试局时应有双方的王，缺王会抛出 `std::logic_error`。 |
| `ruleFor(kind).attacks(board,a,t)` | 输入盘内坐标和对应的非空棋子。兵斜攻空格，王仅攻邻格，被钉棋子仍有攻击范围。B 汇总全盘攻击。 |
| `ruleFor(kind).canReach(board,a,t)` | B 先过滤己方目标，再查普通走法。兵的前进与斜吃分开。易位、过路吃子、升变及王安全由 B 处理。 |

### Position 的初值与更新

| 字段 | A 设置的标准初值 | B 试走时更新 |
|---|---|---|
| `board`、`turn` | 双方各 16 子，白先 | 在副本执行整步并换边 |
| `castling` | `whiteKingSide`、`whiteQueenSide`、`blackKingSide`、`blackQueenSide` 均为真 | 王动清本方两项，原车移动或在起始格被吃清对应权利 |
| `enPassantTarget` | `{-1,-1}`，用 `inside()` 判断有无 | 清除旧目标，兵双步时设置跨过的格子 |
| `halfmoveClock` | 0 | 兵动或吃子归零，其他步加一 |
| `fullmoveNumber` | 1 | 黑方走完加一 |

C 的 `Game::tryMove(Move)` 在成功时提交副本并追加历史。拒绝时保留原局。C 可通过 `getHistory()` 读取已接受的走法。

## 验证范围

在 Windows 上用 g++ 16.2.0、C++11 验证。下列两组测试的依赖不同。

| 测试 | 输入和预期 | 迁移时的结果 |
|---|---|---|
| A 独立测试 | 标准新局全部 64 格、空盘、越界、复制隔离和六子攻击。d2 挡住 c1 的象，移开后可达 h6，空盘 d4 的后控制 27 格 | 通过，仅链接 A 模块 |
| 接口兼容测试 | 初始 b1d2 被拒且历史为空，b1c3 后轮黑方，a7a6 后轮白方。检验易位途经格及吃过路兵后暴露的车线 | 使用团队的 Game 头文件和教学版普通步裁判验证，未验证完整特殊步 |
| 开局计数 | 从标准局枚举前四层，预期 20、400、8902、197281 | 教学版裁判实测与预期相同，仅适用于标准开局前四层 |

团队基线还没有 B 的 `rules.hpp` 和 `rules.cpp`。教学版裁判仅用于临时验证，未纳入仓库。B 的 `Rules::tryStep`、`Rules::attacked` 和 `Result` 接入后，可在独立编译命令中加上 `-DCHESS_TEST_RULES` 和 `src/rules.cpp` 重跑兼容测试。

团队测试入口可以包含 [test_a.hpp](tests/test_a.hpp) 并调用 `testA::run()`。裁判就绪后再包含 [test_a_integration.hpp](tests/test_a_integration.hpp) 并调用 `testA::runIntegration()`。

## 协助记录

OpenAI Codex 根据 Chess-Lesson 教学示例和小组分工协助实现并迁移棋盘、棋子规则与测试，适配团队共享类型，执行本地编译和验证。个人提交时另行记录自己的修改和复核过程。
