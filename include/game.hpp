#pragma once

#include "types.hpp"
#include "board.hpp"  // Board、Position（含 board 和 turn）
#include "rules.hpp"  // Rules、Result、Rules::tryStep
#include <cstddef>
#include <string>
#include <vector>

class Game {
private:
    Position current;
    Rules rules;
    std::vector<Move> history;  // 只记录正式接受的着法
    // previous[i] 是 history[i] 落子前的局面，用于重复和棋与还原自定义开局。
    std::vector<Position> previous;

public:
    // 以下仅声明的函数由 C 同学在 game.cpp / save.cpp 定义。
    // 默认构造和 reset 均须摆好标准初始盘、白方先走、历史清空。
    Game();
    void reset();

    // 测试时可以直接传入一个已摆好的合法局面。
    explicit Game(const Position& start) : current(start) {}

    // GUI 查询。调用者应先用 Square::inside() 排除棋盘外的点击。
    Piece getPiece(int file, int rank) const {
        return current.board.at(Square{file, rank});
    }
    Color getCurrentPlayer() const { return current.turn; }

    // 返回可高亮的终点，不修改当前局面。四种升变共用一个终点。
    // 起点越界、空格、非当前方棋子或已终局时返回空列表。
    std::vector<Square> getLegalMoves(int file, int rank) const;

    // 返回当前对局状态。终局时不再允许落子。
    GameStatus getStatus() const;

    // GUI 入口。普通步 game.tryMove({4,1}, {4,3})。
    // 升变示例 game.tryMove({0,6}, {0,7}, Kind::Queen)。
    // 实现时先检查终局，再复用下方的 Move 重载，避免重复提交。
    bool tryMove(Square from, Square to, Kind promotion = Kind::None);

    // 保留 Chess-Lesson 原测试使用的底层接口，返回详细判定结果。
    // 此入口只执行 Rules 的单步检查，不检查整局是否结束。
    // GUI、电脑对战使用上方的 bool 入口。
    Result tryMove(Move m) {
        Position next;
        Result result = rules.tryStep(current, m, next);
        if (result == Result::Ok) {
            previous.push_back(current);
            history.push_back(m);
            current = next;
        }
        return result;
    }

    // 保存成功返回 true。读档应先在临时对象中验证，失败保留原对局。
    bool save(const std::string& filename) const;
    bool load(const std::string& filename);

    // 只读接口供测试、存档和引擎使用。plies 是单方走棋的总次数。
    const Position& position() const { return current; }
    const std::vector<Move>& getHistory() const { return history; }
    std::size_t plies() const { return history.size(); }
};
