#include "rules.hpp"
#include <cstdlib>

bool Rules::attacked(const Board& board,Square target,Color by)const
{
    for(int r = 0; r < 8; ++r)
    {
        for (int f = 0; f < 8; ++f)
        {
            Square from{f,r};
            Piece p = board.at(from);

            //判断是否为空
            if (p.kind == Kind::None) continue;

            //判断是否颜色是否符合需要
            if (p.color != by) continue;

            //获取curr上棋子的规则
            const PieceRule& rule = ruleFor(p.kind);
            if (rule.attacks(board,from,target))
            {
                return true;
            }
        }
    }
    return false;
}

bool Rules::isInCheck(const Board& board, Color side) const
{
    Square king = board.kingOf(side);
    Color enemy = other(side);

    return attacked(board,king,enemy);
}

Result Rules::tryStep(const Position& curr, Move move, Position& next) const
{
    Square from = move.from;
    Square to = move.to;
    //先判断坐标是否有效
    if(!from.inside() || !to.inside()) return Result::Outside;

    //判断起点终点是否相同
    if(from == to) return Result::SameSquare;

    //开始取棋子
    Piece moving = curr.board.at(from);
    Piece target = curr.board.at(to);

    //判断起点是否为空
    if(moving.empty()) return Result::Empty;

    //判断是否轮到棋子所属玩家
    Color turn = curr.turn;
    if(moving.color != turn) return Result::WrongTurn;

    //判断终点是否有己方棋子 

    if (!target.empty() && target.color == turn) return Result::Friendly;
    if (target.kind == Kind::King) return Result::KingTarget;

    Position trial = curr;
    bool pawnMove = moving.kind == Kind::Pawn;
    bool promotion = pawnMove && to.rank == (turn == Color::White ? 7 : 0);
    if (move.promotion != Kind::None &&
        (!promotion || (move.promotion != Kind::Queen && move.promotion != Kind::Rook &&
                        move.promotion != Kind::Bishop && move.promotion != Kind::Knight)))
        return Result::InvalidPromotion;

    bool castle = moving.kind == Kind::King && canCastle(curr, move);
    bool isEnPassant = pawnMove && canEnPassant(curr, move);
    if (!castle && !isEnPassant && !ruleFor(moving.kind).canReach(curr.board, from, to))
        return Result::BadPath;

    // 普通步和特殊步共用起点清空、终点落子。
    trial.board.put(from, Piece{});
    trial.board.put(to, promotion && move.promotion != Kind::None
                        ? Piece{move.promotion, turn} : moving);
    if (castle) {
        Square a{to.file == 6 ? 7 : 0, from.rank};
        Square b{to.file == 6 ? 5 : 3, from.rank};
        trial.board.put(b, trial.board.at(a));
        trial.board.put(a, Piece{});
    } else if (isEnPassant) {
        trial.board.put({to.file, from.rank}, Piece{});
    }
    if (isInCheck(trial.board, turn)) return Result::SelfCheck;
    if (promotion && move.promotion == Kind::None) return Result::NeedsPromotion;
    bool capture = !target.empty() || isEnPassant;//如果五十个完整回合没有动兵或者吃子则可以判和
    if(pawnMove || capture) 
        trial.halfmoveClock = 0;
    else 
        trial.halfmoveClock += 1;
    
    
    trial.turn =other(curr.turn);
    if (turn == Color::Black)
    {
        trial.fullmoveNumber += 1;
    }

    //动子方的过路兵状态
    trial.enPassantTarget = {-1,-1};
    if (pawnMove)
    {
        int dr = to.rank - from.rank;
        if ((moving.color == Color::White && dr == 2) ||
            (moving.color == Color::Black && dr == -2))
        {
            int epRank = from.rank + dr / 2;//对方可以斜着进来吃的格子，标记好给对方回合使用
            trial.enPassantTarget = Square{from.file, epRank};
        }
    }


    // 王、车移动更新易位权
    if (moving.kind == Kind::King)
    {
        if (moving.color == Color::White)
        {
            trial.castling.whiteKingSide = false;
            trial.castling.whiteQueenSide = false;
        }
        else
        {
            trial.castling.blackKingSide = false;
            trial.castling.blackQueenSide = false;
        }
    }
    else if (moving.kind == Kind::Rook)
    {
        if (from == Square{0, 0}) trial.castling.whiteQueenSide = false;
        if (from == Square{7, 0}) trial.castling.whiteKingSide = false;
        if (from == Square{0, 7}) trial.castling.blackQueenSide = false;
        if (from == Square{7, 7}) trial.castling.blackKingSide = false;
    }
    if (target.kind == Kind::Rook)
    {
        if (to == Square{0, 0}) trial.castling.whiteQueenSide = false;
        if (to == Square{7, 0}) trial.castling.whiteKingSide = false;
        if (to == Square{0, 7}) trial.castling.blackQueenSide = false;
        if (to == Square{7, 7}) trial.castling.blackKingSide = false;
    }

    next = trial;
    return Result::Ok;
}

//枚举当前所有合法走法
std::vector<Move> Rules::legalMovesFrom(const Position& curr, Square from) const
{
    std::vector<Move> res;


    if (!from.inside()) return res;
    Piece p = curr.board.at(from);
    if (p.empty() || p.color != curr.turn) return res;
    for (int r = 0; r < 8; ++r)
    {
        for (int f = 0; f < 8; ++f)
        {
            Square to{f,r};

            Position next;
            if (p.kind == Kind::Pawn && to.rank == (p.color == Color::White ? 7 : 0)) {
                for (Kind k : {Kind::Queen, Kind::Rook, Kind::Bishop, Kind::Knight}) {
                    Move m{from,to,k};
                    if (tryStep(curr,m,next) == Result::Ok) res.push_back(m);
                }
            } else {
                Move m{from,to};
                if (tryStep(curr,m,next) == Result::Ok) res.push_back(m);
            }
        }
    }

    return res;
}

std::vector<Move> Rules::legalMoves(const Position& curr) const
{
    std::vector<Move> all;
    Color side = curr.turn;
    for (int r = 0; r < 8; ++r)
    {
        for (int f = 0; f < 8; ++f)
        {
            Square from{f,r};
            Piece p = curr.board.at(from);

            //只遍历自己的棋子
            if(!p.empty() && p.color == side)
            {
                auto part = legalMovesFrom(curr,from);
                all.insert(all.end(),part.begin(),part.end());
            }
        }
    }
    return all;
}

bool Rules::canCastle(const Position& curr, Move move) const
{
    Square from = move.from;
    Square to = move.to;
    Piece king = curr.board.at(from);

    if (king.kind != Kind::King) return false;
    Color side = king.color;
    //王若移动过则不能易位
    if (!((side == Color::White && from.rank == 0 && from.file == 4) ||
          (side == Color::Black && from.rank == 7 && from.file == 4)))
        return false;
    //若不是指定走两个则不是易位
    bool kingSide = (to.file == 6);
    bool queenSide = (to.file == 2);
    if(!kingSide && !queenSide) return false;

    bool hasRight = false;
    if (side == Color::White)
    {
        if (kingSide) hasRight = curr.castling.whiteKingSide;
        if (queenSide) hasRight = curr.castling.whiteQueenSide;
    }
    else 
    {
        if (kingSide) hasRight = curr.castling.blackKingSide;
        if (queenSide) hasRight = curr.castling.blackQueenSide;
    }
    if(!hasRight) return false;

    if (to.rank != from.rank) return false;
    Square corner{kingSide ? 7 : 0, from.rank};
    Piece rook = curr.board.at(corner);
    if (rook.kind != Kind::Rook || rook.color != side) return false;
    if (!curr.board.clearPath(from, corner)) return false;
    if (attacked(curr.board, from, other(side))) return false;
    Square mid{kingSide ? 5 : 3, from.rank};
    Board temp = curr.board;
    temp.put(from, Piece{});
    temp.put(mid, king);
    // 终点在 tryStep 完成王车移动后检查。
    return !attacked(temp, mid, other(side));
}

bool Rules::canEnPassant(const Position& curr, Move move) const
{
    Square from = move.from;
    Square to   = move.to;
    Piece pawn = curr.board.at(from);
    if (pawn.kind != Kind::Pawn) return false;

    // 目标必须正好是当前记录的吃过路兵格
    if (to != curr.enPassantTarget)
        return false;

    Color side = pawn.color;

    if (!curr.board.at(to).empty() || std::abs(to.file - from.file) != 1)
        return false;
    if (from.rank != (side == Color::White ? 4 : 3)) return false;
    // 方向：白向上 rank+1，黑向下 rank-1
    int dr = to.rank - from.rank;
    if (!((side == Color::White && dr == 1) ||
          (side == Color::Black && dr == -1)))
        return false;

    // 被吃的敌方兵在同一行、to 的 file
    Square capturedPawnSquare{to.file, from.rank};
    Piece victim = curr.board.at(capturedPawnSquare);
    if (victim.kind != Kind::Pawn || victim.color == side)
        return false;

    return true;
}

GameStatus Rules::getStatus(const Position& curr) const
{
    if (curr.halfmoveClock >= 100) {
        return GameStatus::Draw;
    }

    Color turn = curr.turn;
    bool check = isInCheck(curr.board,turn);
    auto moves = legalMoves(curr);
    bool noMoves = moves.empty();

    //判断当前状态 
    if(!check && !noMoves) return GameStatus::Playing;
    else if(!check && noMoves) return GameStatus::Draw;
    else if(check && !noMoves) return GameStatus::Check;
    else 
    {
        if(turn == Color::White) return GameStatus::BlackWin;
        else return GameStatus::WhiteWin;
    }
}
