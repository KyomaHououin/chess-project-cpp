#include "game.hpp"
#include "cpu.hpp"
#include "save_paths.hpp"
#include "console.hpp"
#include "notation.hpp"
#include "test_a_integration.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
// 即使关闭了 assert，也会报告失败的表达式，最后返回非零退出码。
#define CHECK(...) do { if (!(__VA_ARGS__)) throw std::runtime_error( \
    std::string(__FILE__) + ":" + std::to_string(__LINE__) + "  " + #__VA_ARGS__); } while (false)

const Color white = Color::White, black = Color::Black;

struct TestFile {
    std::string slot = "test" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    std::string path = saves::path(slot);
    TestFile() { CHECK(saves::ensureDirectory()); }
    ~TestFile() { std::remove(path.c_str()); }
};

void play(Game& game, const std::string& moves) {
    std::istringstream input(moves);
    std::string token;
    while (input >> token) {
        Move m;
        if (!notation::parseMove(token, m) || !game.tryMove(m.from, m.to, m.promotion))
            throw std::runtime_error("rejected " + token);
    }
}

void checkSamePosition(const Position& x, const Position& y) {
    for (int r = 0; r < 8; ++r)
        for (int f = 0; f < 8; ++f) CHECK(x.board.at({f,r}) == y.board.at({f,r}));
    CHECK(x.turn == y.turn);
    CHECK(x.enPassantTarget == y.enPassantTarget);
    CHECK(x.halfmoveClock == y.halfmoveClock && x.fullmoveNumber == y.fullmoveNumber);
    CHECK(x.castling.whiteKingSide == y.castling.whiteKingSide);
    CHECK(x.castling.whiteQueenSide == y.castling.whiteQueenSide);
    CHECK(x.castling.blackKingSide == y.castling.blackKingSide);
    CHECK(x.castling.blackQueenSide == y.castling.blackQueenSide);
}

void checkSameGame(const Game& a, const Game& b) {
    checkSamePosition(a.position(), b.position());
    CHECK(a.getHistory() == b.getHistory());
    CHECK(a.getStatus() == b.getStatus());
}

void opening() {
    Game game;
    int pieces = 0;
    for (int i = 0; i < 64; ++i)
        if (!game.getPiece(i % 8, i / 8).empty()) ++pieces;
    CHECK(pieces == 32 && game.plies() == 0);
    CHECK(game.getCurrentPlayer() == white && game.getStatus() == GameStatus::Playing);
    CHECK(game.getPiece(4,1) == Piece(Kind::Pawn, white));
}

void targets() {
    Game game;
    const std::vector<Square> moves = game.getLegalMoves(4,1);
    CHECK(moves.size() == 2);
    CHECK(std::find(moves.begin(), moves.end(), Square{4,2}) != moves.end());
    CHECK(std::find(moves.begin(), moves.end(), Square{4,3}) != moves.end());
    CHECK(game.getLegalMoves(4,6).empty() && game.getLegalMoves(4,3).empty());
    CHECK(game.getLegalMoves(-1,2).empty() && game.getLegalMoves(8,8).empty());
    checkSameGame(game, Game());
}

void accepted() {
    Game game;
    CHECK(game.tryMove({4,1}, {4,3}));
    CHECK(game.getPiece(4,1).empty() && game.getPiece(4,3) == Piece(Kind::Pawn, white));
    CHECK(game.getCurrentPlayer() == black && game.plies() == 1);
    CHECK(game.getHistory().front() == Move({4,1},{4,3}));
    CHECK(game.position().enPassantTarget == Square{4,2});
}

void rejected() {
    Game game;
    CHECK(!game.tryMove({4,1}, {4,4})); // 兵不能直进三格
    CHECK(!game.tryMove({4,6}, {4,4})); // 不是黑方回合
    CHECK(!game.tryMove({4,2}, {4,3})); // 空格
    CHECK(!game.tryMove({-1,0}, {0,0}));
    CHECK(!game.tryMove({4,1}, {8,3}));
    CHECK(!game.tryMove({4,1}, {4,3}, Kind::Queen));
    checkSameGame(game, Game());
    play(game, "e2e4");
    const Game before = game;
    CHECK(!game.tryMove({4,3}, {4,4}));
    checkSameGame(game, before);
}

void restart() {
    Game game;
    play(game, "e2e4 e7e5 e1e2");
    game.reset();
    checkSameGame(game, Game());
}

void checkResponse() {
    Game game;
    play(game, "e2e4 d7d5 f1b5");
    CHECK(game.getStatus() == GameStatus::Check);
    CHECK(!game.tryMove({0,6}, {0,5}));

    // 电脑只负责选步。固定随机种子，检查应将效果，不限定具体走法。
    const Game before = game;
    std::mt19937 rng(2026);
    Move reply;
    CHECK(chooseCpuMove(game, reply, rng));
    checkSameGame(game, before);
    Position next;
    CHECK(Rules().tryStep(game.position(), reply, next) == Result::Ok);
    assert(!Rules().isInCheck(next.board, black));

    play(game, "c7c6");
    CHECK(game.getStatus() == GameStatus::Playing && game.plies() == 4);
}

void checkmate() {
    Game game;
    play(game, "f2f3 e7e5 g2g4 d8h4");
    CHECK(game.getStatus() == GameStatus::BlackWin);
    CHECK(game.getLegalMoves(4,1).empty());
    CHECK(!game.tryMove({4,1}, {4,3}) && game.plies() == 4);
    std::mt19937 rng(2026);
    Move move;
    CHECK(!chooseCpuMove(game, move, rng));
}

void stalemate() {
    Position p;
    p.turn = black;
    p.board.put({0,7}, {Kind::King,black});
    p.board.put({2,5}, {Kind::King,white});
    p.board.put({1,5}, {Kind::Queen,white});
    CHECK(Game(p).getStatus() == GameStatus::Draw);
}

void promotion() {
    Position p;
    p.board.put({4,0}, {Kind::King,white});
    p.board.put({7,7}, {Kind::King,black});
    p.board.put({0,6}, {Kind::Pawn,white});
    Game game(p);
    const std::vector<Square> moves = game.getLegalMoves(0,6);
    CHECK(moves.size() == 1 && moves.front() == Square{0,7});
    CHECK(!game.tryMove({0,6}, {0,7}));
    play(game, "a7a8n");
    CHECK(game.getPiece(0,7) == Piece(Kind::Knight, white));
    TestFile file;
    Game loaded;
    CHECK(game.save(file.path) && loaded.load(file.path));
    checkSameGame(loaded, game);
}

void castle() {
    Game game;
    play(game, "e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 e1g1");
    CHECK(game.getPiece(6,0) == Piece(Kind::King, white));
    CHECK(game.getPiece(5,0) == Piece(Kind::Rook, white));
    CHECK(!game.position().castling.whiteKingSide && !game.position().castling.whiteQueenSide);
    TestFile file;
    Game loaded;
    CHECK(game.save(file.path) && loaded.load(file.path));
    checkSameGame(loaded, game);
}

void saveReload() {
    TestFile file;
    Game game;
    play(game, "e2e4 a7a6 e4e5 d7d5");
    CHECK(game.save(file.path));
    Game loaded;
    CHECK(loaded.load(file.path));
    checkSameGame(loaded, game);
    play(loaded, "e5d6");
    CHECK(loaded.getPiece(3,4).empty() && loaded.getPiece(3,5) == Piece(Kind::Pawn,white));
}

void repetition() {
    Game game;
    const std::string cycle = "g1f3 g8f6 f3g1 f6g8";
    play(game, cycle);
    CHECK(game.getStatus() == GameStatus::Playing);
    TestFile file;
    Game loaded;
    CHECK(game.save(file.path) && loaded.load(file.path));
    play(loaded, cycle);
    CHECK(loaded.getStatus() == GameStatus::Draw);
    CHECK(!loaded.tryMove({4,1},{4,3}) && loaded.getLegalMoves(4,1).empty());
    loaded.reset();
    play(loaded, cycle);
    CHECK(loaded.getStatus() == GameStatus::Playing);
}

void badSave() {
    TestFile file;
    Game game;
    play(game, "d2d4");
    const Game before = game;
    CHECK(!game.load(file.path));
    CHECK(!game.save(""));
    Game other;
    play(other, "e2e4 e7e5");
    CHECK(other.save(file.path));
    std::ifstream input(file.path);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    input.close();
    const std::string data = buffer.str();
    const std::string prefix = data.substr(0, data.find("e7e5"));
    const std::string invalid[] = {"", "BAD_VERSION\n", prefix, prefix + "e7e4\n",
                                   data + "a2a3\n", prefix + "z2a4\n"};
    for (const std::string& bad : invalid) {
        std::ofstream out(file.path);
        out << bad;
        out.close();
        CHECK(!out.fail());
        CHECK(!game.load(file.path));
        checkSameGame(game, before);
    }
}

void consoleCommands() {
    CHECK(saves::path("") == "saves/chess.sav");
    CHECK(saves::path("gui") == "saves/chess_gui.sav");
    CHECK(saves::path("../escape").empty());
    TestFile file;
    Game game;
// 启动和 new 后都要先选择双人模式。
    std::istringstream input("1\n\nMOVES E2\ne2e5\nE2 E4\nmove e7 e5\nsave " + file.slot +
        "\nnew\n1\nload " + file.slot + "\nhistory\nmove new\ne 2e4\nh9h2\nmoves i9\n"
        "move g1 f3 extra\nload bad.name\nquit\ng1f3\n");
    std::ostringstream output;
    runConsole(game, input, output);
    Game expected;
    play(expected, "e2e4 e7e5");
    checkSameGame(game, expected);
    const std::string text = output.str();
    CHECK(text.find("e2 可走 e3 e4") != std::string::npos);
    CHECK(text.find("走法不合法") != std::string::npos);
    CHECK(text.find("1. e2e4\n2. e7e5") != std::string::npos);
    CHECK(text.find("坐标范围") != std::string::npos);
    CHECK(text.find("参数过多") != std::string::npos);
    CHECK(text.find("名称限") != std::string::npos);
    Game cpuGame;
    std::istringstream cpuInput("2 \ne2e4\nquit\n");
    runConsole(cpuGame, cpuInput, output);
    CHECK(cpuGame.plies() == 2 && cpuGame.getCurrentPlayer() == white);
}

// 直接测试正式裁判的返回值，另用 Game 验证整盘的历史、终局和存档。
Position kings(Square wk, Square bk, Color turn = white) {
    Position p;
    p.board.put(wk, {Kind::King,white});
    p.board.put(bk, {Kind::King,black});
    p.turn = turn;
    return p;
}

void expectRejection(const Position& p, Move m, Result expected) {
    const Position before = p;
    Position next = initialPosition();
    next.fullmoveNumber = 42; // 不同于输入，能发现失败时把输入复制到输出的错误。
    const Position untouched = next;
    const Result result = Rules().tryStep(p, m, next);
    if (result != expected)
        throw std::runtime_error("unexpected Result for " + notation::text(m)
            + " (expected " + std::to_string(static_cast<int>(expected))
            + ", got " + std::to_string(static_cast<int>(result)) + ")");
    checkSamePosition(p, before);
    checkSamePosition(next, untouched);
}

void ruleResults() {
    const Position p = initialPosition();
    const Square e2{4,1}, e4{4,3};
    expectRejection(p, {e2,{8,3}}, Result::Outside);
    expectRejection(p, {e2,e2}, Result::SameSquare);
    expectRejection(p, {e4,{4,4}}, Result::Empty);
    expectRejection(p, {{4,6},{4,4}}, Result::WrongTurn);
    expectRejection(p, {{1,0},{3,1}}, Result::Friendly);
    expectRejection(p, {{0,0},{0,3}}, Result::BadPath);
    expectRejection(p, {e2,e4,Kind::Queen}, Result::InvalidPromotion);
    Position end = kings({4,0}, {7,7});
    end.board.put({0,6}, {Kind::Pawn,white});
    expectRejection(end, {{0,6},{0,7}}, Result::NeedsPromotion);
    expectRejection(end, {{0,6},{0,7},Kind::King}, Result::InvalidPromotion);
    expectRejection(end, {{0,6},{0,7},Kind::Pawn}, Result::InvalidPromotion);
    // 单独构造“直接吃王”的请求，正常棋局在将死时已结束。
    end.board.put({7,1}, {Kind::Rook,white});
    expectRejection(end, {{7,1},{7,7}}, Result::KingTarget);

    // 缺王违反 isInCheck 的前提，不能把损坏的棋盘当成“未被将军”。
    Board broken = p.board;
    broken.put({4,0}, Piece{});
    try {
        Rules().isInCheck(broken, white);
        throw std::runtime_error("missing white king was not detected");
    } catch (const std::logic_error& error) {
        // out_of_range 也是 logic_error 的子类，不能把越界误判为通过。
        CHECK(std::string(error.what()) == "missing king");
    }
}

void turnCounters() {
    const Position start = initialPosition();
    Position next;
    CHECK(Rules().tryStep(start, {{6,0},{5,2}}, next) == Result::Ok);
    checkSamePosition(start, initialPosition());
    CHECK(next.turn == black && next.halfmoveClock == 1 && next.fullmoveNumber == 1);
    Game g;
    play(g, "g1f3");
    checkSamePosition(next, g.position());
    play(g, "g8f6 f3e5 b8c6");
    CHECK(g.position().halfmoveClock == 4 && g.position().fullmoveNumber == 3);
    play(g, "e5f7"); // 非兵吃子
    CHECK(g.getPiece(5,6) == Piece(Kind::Knight, white));
    CHECK(g.position().halfmoveClock == 0 && g.position().fullmoveNumber == 3);
    play(g, "f6g8 d2d4");
    CHECK(g.position().halfmoveClock == 0 && g.position().fullmoveNumber == 4);
}

void pinnedRook() {
    Position p = kings({4,0},{7,7});
    p.board.put({4,1}, {Kind::Rook,white});
    p.board.put({4,7}, {Kind::Rook,black});
    const Move sideways{{4,1},{3,1}}, capture{{4,1},{4,7}};
    const Rules rules;
    CHECK(rules.attacked(p.board, sideways.to, white));
    expectRejection(p, sideways, Result::SelfCheck);
    const std::vector<Move> all = rules.legalMoves(p);
    CHECK(std::find(all.begin(), all.end(), sideways) == all.end());
    CHECK(std::count(all.begin(), all.end(), capture) == 1);
    Game game(p);
    play(game, "e2e8");
    CHECK(game.getStatus() == GameStatus::Check);
}

void unsafeCastling() {
    Position p = kings({4,0},{0,7});
    p.board.put({7,0}, {Kind::Rook,white});
    p.castling.whiteKingSide = true;
    // 分别攻击起点 e1、途经格 f1、终点 g1。
    for (int file : {4,5,6}) {
        Position unsafe = p;
        unsafe.board.put({file,7}, {Kind::Rook,black});
        Game game(unsafe);
        const auto targets = game.getLegalMoves(4,0);
        CHECK(std::find(targets.begin(), targets.end(), Square{6,0}) == targets.end());
        CHECK(!game.tryMove({4,0},{6,0}));
        checkSameGame(game, Game(unsafe));
    }
    Game safe(p);
    play(safe, "e1g1");
    CHECK(safe.getPiece(5,0) == Piece(Kind::Rook,white));
}

void longCastleAndCapture() {
    Position p = kings({4,0},{4,7},black);
    p.board.put({0,0}, {Kind::Rook,white});
    p.board.put({0,7}, {Kind::Rook,black});
    p.castling.whiteQueenSide = p.castling.blackQueenSide = true;
    Game game(p);
    play(game, "e8c8");
    CHECK(game.getPiece(2,7) == Piece(Kind::King,black));
    CHECK(game.getPiece(3,7) == Piece(Kind::Rook,black));
    CHECK(game.getPiece(0,7).empty() && game.getPiece(4,7).empty());
    CHECK(!game.position().castling.blackQueenSide && game.position().castling.whiteQueenSide);
    Game capture(p);
    play(capture, "a8a1"); // 黑车离开原位，同时吃掉白方原位车。
    CHECK(!capture.position().castling.blackQueenSide);
    CHECK(!capture.position().castling.whiteQueenSide);
}

void enPassantLimits() {
    Game g;
    play(g, "e2e4 a7a6 e4e5 d7d5 g1f3 g8f6");
    CHECK(!g.position().enPassantTarget.inside());
    const Game before = g;
    CHECK(!g.tryMove({4,4},{3,5}));
    checkSameGame(g, before);
    Game blackCapture;
    play(blackCapture, "a2a3 e7e5 a3a4 e5e4 d2d4 e4d3");
    CHECK(blackCapture.getPiece(3,3).empty());
    CHECK(blackCapture.getPiece(3,2) == Piece(Kind::Pawn,black));
    // f5 和 g5 同时腾空会暴露 e5 的白王。
    Position p = kings({4,4},{0,7});
    p.board.put({5,4}, {Kind::Pawn,white});
    p.board.put({6,4}, {Kind::Pawn,black});
    p.board.put({7,4}, {Kind::Rook,black});
    p.enPassantTarget = {6,5};
    expectRejection(p, {{5,4},{6,5}}, Result::SelfCheck);
}

void allPromotions() {
    Position p = kings({4,0},{7,7},black);
    const Square from{1,1};
    p.board.put(from, {Kind::Pawn,black});
    p.board.put({0,0}, {Kind::Rook,white});
    const auto moves = Rules().legalMovesFrom(p, from);
    CHECK(moves.size() == 8 && Game(p).getLegalMoves(1,1).size() == 2);
    for (Square to : {Square{0,0}, Square{1,0}}) {
        for (Kind k : {Kind::Queen, Kind::Rook, Kind::Bishop, Kind::Knight}) {
            const Move move{from,to,k};
            CHECK(std::count(moves.begin(), moves.end(), move) == 1);
            Game game(p);
            play(game, notation::text(move));
            CHECK(game.getPiece(to.file,0) == Piece(k,black));
            CHECK(game.getPiece(1,1).empty() && game.plies() == 1);
            CHECK(game.getHistory().front() == move);
        }
    }
}

void whiteMateReload() {
    Game g;
    play(g, "e2e4 e7e5 f1c4 b8c6 d1h5 g8f6 h5f7");
    CHECK(g.getStatus() == GameStatus::WhiteWin);
    TestFile file;
    Game loaded;
    CHECK(g.save(file.path) && loaded.load(file.path));
    checkSameGame(loaded, g);
    CHECK(!loaded.tryMove({0,6},{0,5}));
    checkSameGame(loaded, g);
}

void repetitionRights() {
    // 车回到原位也无法恢复易位权，初始局面不能计入后来的重复次数。
    Position p = kings({4,0},{0,7});
    p.board.put({7,0}, {Kind::Rook,white});
    p.castling.whiteKingSide = true;
    Game rook(p);
    const std::string rookCycle = "h1h2 a8b8 h2h1 b8a8";
    play(rook, rookCycle);
    CHECK(!rook.position().castling.whiteKingSide && !rook.tryMove({4,0},{6,0}));
    play(rook, rookCycle);
    CHECK(rook.getStatus() == GameStatus::Playing);
    play(rook, "h1h2");
    CHECK(rook.getStatus() == GameStatus::Draw);

    // e4 后无人能吃过路兵，d5 后白兵可以吃，两种情形的重复计数不同。
    const std::string cycle = "g1f3 g8f6 f3g1 f6g8";
    Game noCapture, canCapture;
    play(noCapture, "e2e4");
    play(noCapture, "g8f6 g1f3 f6g8 f3g1 g8f6 g1f3 f6g8 f3g1");
    CHECK(noCapture.getStatus() == GameStatus::Draw);
    play(canCapture, "e2e4 a7a6 e4e5 d7d5");
    play(canCapture, cycle);
    play(canCapture, cycle);
    CHECK(canCapture.getStatus() == GameStatus::Playing);
    play(canCapture, "g1f3");
    CHECK(canCapture.getStatus() == GameStatus::Draw);
}

void writeFile(const std::string& path, const std::string& data) {
    std::ofstream out(path, std::ios::binary);
    out << data;
    out.close();
    CHECK(!out.fail());
}

void saveBoundaries() {
    TestFile file;
    const std::string board =
        "CHESS_V1\nrnbqkbnr\npppppppp\n........\n........\n"
        "........\n........\nPPPPPPPP\nRNBQKBNR\n";
    const std::string header = board + "w 1111 -1 -1 0 1\n";
    const std::string valid = header + "0\n";
    Game game;
    // 恰好 1 MiB 的合法文件应能载入，额外一个字节就应拒绝。
    const std::string limit = valid + std::string(1024 * 1024 - valid.size(), ' ');
    writeFile(file.path, limit);
    CHECK(game.load(file.path));
    checkSameGame(game, Game());
    play(game, "d2d4");
    const Game before = game;
    auto reject = [&](const std::string& data) {
        writeFile(file.path, data);
        CHECK(!game.load(file.path));
        checkSameGame(game, before);
    };
    reject(limit + " ");
    reject(header + "-1\n");
    reject(header + "20001\n");
    reject(board + "w 1111 -1 -1 -1 1\n0\n");
    reject(board + "x 1111 -1 -1 0 1\n0\n");
    reject(board + "w 1111 3 5 0 1\n0\n"); // d5 没有刚走两格的黑兵
    std::string damaged = valid;
    damaged[valid.find('k')] = '.';
    reject(damaged); // 缺少黑王
    damaged = valid;
    damaged[valid.find("RNBQ")] = '.';
    reject(damaged); // 声称保留长易位权，但缺少 a1 的车
    // 第八步已经三次重复。第九步本身能走，但对局已结束。
    reject(header + "9\ng1f3\ng8f6\nf3g1\nf6g8\ng1f3\ng8f6\nf3g1\nf6g8\ne2e4\n");
}
void mateAtLimit() {
    Position p = kings({5,5}, {7,7});
    p.halfmoveClock = 99;
    p.board.put({6,5}, {Kind::Queen, white});
    Game mate(p), draw(p);
    CHECK(mate.tryMove({6,5}, {6,6}));
    CHECK(mate.getStatus() == GameStatus::WhiteWin);
    CHECK(draw.tryMove({6,5}, {6,4}));
    CHECK(draw.getStatus() == GameStatus::Draw);
}
} // namespace

int main() {
    struct Test { const char* name; void (*run)(); };
    const Test tests[] = {
        {"01 initial state", opening}, {"02 legal targets", targets},
        {"03 move and history", accepted}, {"04 rejection preserves state", rejected},
        {"05 reset", restart}, {"06 check and response", checkResponse},
        {"07 checkmate", checkmate}, {"08 stalemate", stalemate},
        {"09 promotion and custom save", promotion}, {"10 castling", castle},
        {"11 save, reload and en passant", saveReload}, {"12 threefold repetition", repetition},
        {"13 invalid files preserve state", badSave}, {"14 console commands", consoleCommands},
        {"15 rule errors and unchanged output", ruleResults}, {"16 move counters", turnCounters},
        {"17 pinned rook", pinnedRook}, {"18 castling under attack", unsafeCastling},
        {"19 long castling and rook capture", longCastleAndCapture},
        {"20 en passant restrictions", enPassantLimits}, {"21 all promotions", allPromotions},
        {"22 white checkmate after reload", whiteMateReload},
        {"23 repetition and special rights", repetitionRights},
        {"24 save format and size limits", saveBoundaries},
        {"25 board and pieces", testA::run}, {"26 integration and opening counts", testA::runIntegration},
        {"checkmate at halfmove 100", mateAtLimit}
    };
    int failures = 0;
    for (const Test& test : tests) {
        try {
            test.run();
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& e) {
            ++failures;
            std::cerr << "[FAIL] " << test.name << " - " << e.what() << '\n';
        }
    }
    const int total = sizeof(tests) / sizeof(tests[0]);
    std::cout << total - failures << "/" << total << " C++ test groups passed.\n";
    return failures == 0 ? 0 : 1;
}
