#include "cpu.hpp"
#include "console.hpp"
#include "game.hpp"
#include "notation.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <random>
namespace {
static void selectMode(std::istream& in, std::ostream& out,
                       bool& vsComputer, Color& computerColor)
{
    out << "\n================ 选择模式 ================\n"
        << "  1. 双人对战 (Player vs Player)\n"
        << "  2. 人机对战 (你执白，电脑执黑)\n"
        << "========================================\n"
        << "请输入序号: " << std::flush;

    std::string line;
    while (true) {
        if (!std::getline(in, line)) {
            vsComputer = false; // 输入异常默认双人
            return;
        }
        std::istringstream choice(line);
        std::string mode, extra;
        choice >> mode;
        if (mode == "1" && !(choice >> extra)) {
            vsComputer = false;
            out << "已开启双人模式\n";
            return;
        }
        if (mode == "2" && !(choice >> extra)) {
            vsComputer = true;
            computerColor = Color::Black;
            out << "已开启人机模式，你执白先行\n";
            return;
        }
        out << "输入无效，请输入 1 或 2: " << std::flush;
    }
}

void help(std::ostream& out) {
    out << "  moves e2     查看合法落点，也可只输入 e2\n"
        << "  e2e4         走棋，也可输入 e2 e4 或 move e2 e4\n"
        << "  a7a8q        兵升变，末尾用 q 后、r 车、b 象或 n 马\n"
        << "  board        查看棋盘       history      查看棋谱\n"
        << "  save [名称]  保存对局       load [名称]  恢复对局\n"
        << "  new          重新开始       quit         退出\n"
        << "  help         显示命令。退出和重开前请先保存。\n";
}

void showBoard(const Game& game, std::ostream& out) {
    out << "\n    a b c d e f g h\n  +-----------------+\n";
    for (int r = 7; r >= 0; --r) {
        out << r + 1 << " |";
        for (int f = 0; f < 8; ++f)
            out << ' ' << notation::symbol(game.getPiece(f, r));
        out << " | " << r + 1 << '\n';
    }
    out << "  +-----------------+\n    a b c d e f g h\n\n";
    const char* side = game.getCurrentPlayer() == Color::White ? "白方" : "黑方";
    switch (game.getStatus()) {
        case GameStatus::Playing:  out << "轮到" << side << "走棋。"; break;
        case GameStatus::Check:    out << side << "被将军，请应将。"; break;
        case GameStatus::WhiteWin: out << "白方获胜。"; break;
        case GameStatus::BlackWin: out << "黑方获胜。"; break;
        case GameStatus::Draw:     out << "和棋。"; break;
    }
    out << "  已走 " << game.plies() << " 步\n";
}

void showTargets(const Game& game, Square from, std::ostream& out) {
    if (!from.inside()) {
        out << "坐标范围是 a1 到 h8，例如 moves e2。\n";
        return;
    }
    const std::vector<Square> targets = game.getLegalMoves(from.file, from.rank);
    if (targets.empty()) {
        out << "这个位置没有可走的棋步。\n";
        return;
    }
    out << notation::text(from) << " 可走";
    for (Square to : targets) out << ' ' << notation::text(to);
    out << '\n';
}

void play(Game& game, const std::string& first, const std::string& second, std::ostream& out) {
    Move m;
    if ((!second.empty() && first.size() != 2) || !notation::parseMove(first + second, m)) {
        out << "输入有误。走棋示例 e2e4，输入 help 查看命令。\n";
        return;
    }
    if (game.tryMove(m.from, m.to, m.promotion)) {
        out << "已走 " << notation::text(m) << '\n';
        showBoard(game, out);
        return;
    }
    const GameStatus status = game.getStatus();
    const Piece piece = game.getPiece(m.from.file, m.from.rank);
    if (status != GameStatus::Playing && status != GameStatus::Check)
        out << "对局已结束，可输入 new 重新开始。\n";
    else if (piece.empty()) out << "起点没有棋子。\n";
    else if (piece.color != game.getCurrentPlayer()) out << "请走当前一方的棋子。\n";
    else if (piece.kind == Kind::Pawn && (m.to.rank == 0 || m.to.rank == 7)
             && m.promotion == Kind::None)
        out << "请在升变走法末尾加 q、r、b 或 n，例如 a7a8q。\n";
    else {
        out << "走法不合法，棋局未变。";
        showTargets(game, m.from, out);
    }
}

void fileCommand(Game& game, bool saving, const std::string& slot, std::ostream& out) {
    // 限制为当前目录的棋谱，避免误把源文件当作存档覆盖。
    if (slot.size() > 32 || slot.find_first_not_of(
            "abcdefghijklmnopqrstuvwxyz0123456789_-") != std::string::npos) {
        out << "名称限 1 到 32 个英文字母、数字、下划线或短横线。\n";
        return;
    }
    const std::string path = slot.empty() ? "chess.sav" : "chess_" + slot + ".sav";
    if (saving) {
        out << (game.save(path) ? "已保存 " : "保存失败 ") << path << '\n';
    } else if (game.load(path)) {
        out << "已读取 " << path << '\n';
        showBoard(game, out);
    } else {
        out << "读取失败，棋局未变。请检查 " << path << " 是否存在且内容有效。\n";
    }
}
} // namespace

void runConsole(Game& game, std::istream& in, std::ostream& out) {
    out << "国际象棋\n"
        << "大写为白方，小写为黑方。K 王、Q 后、R 车、B 象、N 马、P 兵。\n";
    help(out);
    showBoard(game, out);
    std::string line;

    bool vsComputer = false;
    Color computerColor = Color::Black;
    std::mt19937 rng(std::random_device{}());
    bool cpuBroken = false; // 新增：标记本局电脑是否异常

    selectMode(in, out, vsComputer, computerColor);

    while (true) {
        GameStatus status = game.getStatus();
        bool gameActive = (status == GameStatus::Playing || status == GameStatus::Check);

        if (vsComputer && gameActive && game.getCurrentPlayer() == computerColor && !cpuBroken) {
            Move aiMove;
            bool moveSelected = chooseCpuMove(game, aiMove, rng);

            // 选棋失败：直接报错、关闭人机模式、跳过本轮后续逻辑
            if (!moveSelected) {
                out << "\n错误：电脑无法选出合法走法，本局终止。\n";
                out << "输入 new 可重新选择模式开启新对局，输入 quit 退出程序。\n";
                cpuBroken = true;
                continue;
            }

            // 选棋成功才执行走棋
            bool moveOk = game.tryMove(aiMove.from, aiMove.to, aiMove.promotion);
            if (!moveOk) {
                out << "\n错误：电脑走法执行失败，本局终止。\n";
                out << "输入 new 可重新选择模式开启新对局，输入 quit 退出程序。\n";
                cpuBroken = true;
                continue;
            }

            // 走棋成功：输出+刷新棋盘+进入下一轮
            out << "Computer plays: " << notation::text(aiMove) << '\n';
            showBoard(game, out);
            continue;
        }
        


        out << "\n> " << std::flush;
        if (!std::getline(in, line)) break;
        std::transform(line.begin(), line.end(), line.begin(), notation::lower);
        std::istringstream input(line);
        std::string cmd, arg, extra;
        if (!(input >> cmd)) continue;
        input >> arg;
        // 电脑异常时仍允许重开，交给下方的公共处理逻辑。
        if (cpuBroken && !(arg.empty() && (cmd == "new" || cmd == "reset"))) {
            if (arg.empty() && (cmd == "quit" || cmd == "exit")) {
                break;
            } else if (arg.empty() && cmd == "help") {
                help(out);
            } else if (arg.empty() && cmd == "board") {
                showBoard(game, out);
            } else {
                out << "本局已终止，无法执行该命令。输入 new 重开新局，输入 quit 退出。\n";
            }
            continue;
        }

        if (cmd == "move") {
            std::string target;
            input >> target;
            if (input >> extra) out << "参数过多，输入 help 查看用法。\n";
            else play(game, arg, target, out);
        } else if (input >> extra) {
            out << "参数过多，输入 help 查看用法。\n";
        } else if (cmd == "save" || cmd == "load") {
            fileCommand(game, cmd == "save", arg, out);
        } else if (cmd == "moves") {
            showTargets(game, notation::parseSquare(arg), out);
        } else if (cmd.size() == 2 && arg.empty()) {
            showTargets(game, notation::parseSquare(cmd), out);
        } else if (arg.empty() && (cmd == "quit" || cmd == "exit")) {
            break;
        } else if (arg.empty() && cmd == "help") {
            help(out);
        } else if (arg.empty() && cmd == "board") {
            showBoard(game, out);

        } else if (arg.empty() && (cmd == "new" || cmd == "reset")) {
            selectMode(in, out, vsComputer, computerColor);
            game.reset();
            cpuBroken = false; // 新对局重置电脑异常标记
            showBoard(game, out);
        } else if (arg.empty() && cmd == "history") {
            if (game.plies() == 0) out << "还没有走棋。\n";
            std::size_t n = 0;
            for (const Move& m : game.getHistory())
                out << ++n << ". " << notation::text(m) << '\n';
        } else {
            play(game, cmd, arg, out);
        }
    }
}
