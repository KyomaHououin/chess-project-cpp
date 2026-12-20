#pragma once
#include "types.hpp"
#include "board.hpp"
#include "pieces.hpp"


#include <vector>
//用来判断一步棋是否合法以及为什么
enum class Result {
    Ok,
    Outside,
    SameSquare,
    Empty,
    WrongTurn,
    Friendly,
    KingTarget,
    BadPath,
    NeedsPromotion,
    SelfCheck,
    InvalidPromotion  // 非升变走法指定了升变棋子，或选择了王、兵等非法类型
};

class Rules {
    private:    
    // 1. 王车易位：查权利、王车原位、路径、起点及途经格安全。    
    // 终点安全由 tryStep 在同时移动王和车后检查。    
    bool canCastle(
        const Position& current, Move move
        ) const;
    // 2. 吃过路兵：查过路目标、兵的方向和相邻敌兵。    
    // tryStep 在副本上移除被吃兵，再检查己王是否安全。    
    bool canEnPassant(
        const Position& current, Move move
        ) const;
    public:    
    // 3. by 方是否控制 target？兵斜攻，王只攻邻格，被钉住的子仍可控制格子。    
    // 使用 PieceRule::attacks，不调用 tryStep 或 legalMoves，避免循环递归。    
    bool attacked(
        const Board& board, Square target, Color by
        ) const;
        // 4. 查询 side 的王是否被将军。前提：双方各有一王。    
    bool isInCheck(
        const Board& board, Color side
        ) const;
    // 5. 在局面副本上试走。调用时 current 与 next 使用两个不同的对象。    
    // 失败：current 和 next 都保持原样。    
    // 成功：next 包含走后的棋盘、更新的特殊权利、计数和已切换的走方。    
    // 本函数不追加历史，也不调用 getStatus；正式提交交给 Game。    
    Result tryStep(
        const Position& current, Move move, Position& next
        ) const;
        // 6. 枚举指定起点的合法着法。越界、空格或非当前方棋子返回空列表。    
    // 同一终点的后、车、象、马升变分别保留。GUI 高亮时由 Game 去重。    
    std::vector<Move> legalMovesFrom(
        const Position& current, Square from
        ) const;
        // 7. 汇总当前走方所有棋子的合法着法，不修改对局。    
    std::vector<Move> legalMoves(
        const Position& current
        ) const;
    // 8. 无合法步且被将：对方胜；无合法步且未被将：逼和。    
    // 有合法步时区分 Check 和 Playing。依赖历史的重复和棋由 Game 处理。    
    GameStatus getStatus(
        const Position& current
        ) const;
};