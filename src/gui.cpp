// Windows 图形入口单独编译，普通终端构建不需要链接 GDI+。
#ifdef CHESS_GUI
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <gdiplus.h>
#include "gui.hpp"
#include "save_paths.hpp"
#include "cpu.hpp"
#include "notation.hpp"
#include <algorithm>
#include <string>

namespace {
namespace gd = Gdiplus;
using std::wstring;
using gd::RectF;
using gd::Graphics;
using Ink = gd::Color;
const Ink paper(244,242,233), muted(163,173,180), green(176,216,135),
    dark(26,30,35), panel(37,43,49), button(52,60,68), black(25,28,32);
const int width = 1080, height = 780, cell = 84, left = 28, top = 54;
const wchar_t *ui = L"Microsoft YaHei UI";
const std::string slot = saves::path("gui");
const Kind promotions[] = {Kind::Queen, Kind::Rook, Kind::Bishop, Kind::Knight};

void fill(Graphics& g, RectF r, Ink c, float radius = 0) {
    gd::SolidBrush brush(c);
    if (!radius) { g.FillRectangle(&brush, r); return; }
    gd::GraphicsPath path;
    float d = radius * 2, x = r.GetRight()-d, y = r.GetBottom()-d;
    path.AddArc(r.X,r.Y,d,d,180,90);
    path.AddArc(x,r.Y,d,d,270,90);
    path.AddArc(x,y,d,d,0,90);
    path.AddArc(r.X,y,d,d,90,90);
    path.CloseFigure();
    g.FillPath(&brush,&path);
}

void label(Graphics& g, RectF r, const wstring& s, float size, Ink c,
           bool bold = false, const wchar_t* face = ui,
           gd::StringAlignment align = gd::StringAlignmentCenter) {
    gd::Font font(face,size,bold ? gd::FontStyleBold : gd::FontStyleRegular,gd::UnitPixel);
    gd::SolidBrush brush(c);
    gd::StringFormat format;
    format.SetAlignment(align);
    format.SetLineAlignment(gd::StringAlignmentCenter);
    format.SetFormatFlags(gd::StringFormatFlagsNoWrap | gd::StringFormatFlagsNoClip);
    g.DrawString(s.c_str(),-1,&font,r,&format,&brush);
}

// 棋子在 84 × 84 的局部坐标系中绘制，避免依赖额外的字体或图片文件。
void piece(Graphics& g, RectF box, Piece p) {
    if (p.empty()) return;
    auto state=g.Save();
    g.TranslateTransform(box.X,box.Y);
    g.ScaleTransform(box.Width/cell,box.Height/cell);
    bool white=p.color==Color::White;
    gd::SolidBrush body(white ? Ink(255,252,242) : Ink(36,39,43));
    gd::Pen edge(Ink(21,23,26),2.6f);
    gd::Pen detail(white ? Ink(31,34,37) : Ink(201,199,187),2.1f);
    edge.SetLineJoin(gd::LineJoinRound);
    detail.SetLineCap(gd::LineCapRound,gd::LineCapRound,gd::DashCapRound);
    auto shape=[&](gd::GraphicsPath& path) {
        path.CloseFigure();
        g.FillPath(&body,&path);
        g.DrawPath(&edge,&path);
    };
    auto circle=[&](int x,int y,int r) {
        g.FillEllipse(&body,x-r,y-r,2*r,2*r);
        g.DrawEllipse(&edge,x-r,y-r,2*r,2*r);
    };
    auto line=[&](int x,int y,int u,int v) { g.DrawLine(&detail,x,y,u,v); };
    gd::GraphicsPath path;
    switch (p.kind) {
    case Kind::Pawn:
        path.AddBezier(25,61,25,52,36,51,36,37);
        path.AddLine(36,37,48,37);
        path.AddBezier(48,37,48,51,59,52,59,61);
        shape(path);
        circle(42,29,11);
        line(35,42,49,42);
        break;
    case Kind::Rook: {
        const gd::Point tower[]={{21,15},{31,15},{31,23},{37,23},{37,15},{47,15},
            {47,23},{53,23},{53,15},{63,15},{63,30},{56,36},{56,54},{62,61},
            {22,61},{28,54},{28,36},{21,30}};
        path.AddPolygon(tower,sizeof(tower)/sizeof(tower[0]));
        shape(path);
        line(25,30,59,30);
        line(30,36,54,36);
        line(30,54,54,54);
        break;
    }
    case Kind::Knight: {
        path.AddBezier(21,62,21,51,44,47,44,34);
        path.AddLine(44,34,27,43);
        path.AddBezier(27,43,24,51,13,45,16,38);
        path.AddLine(16,38,31,20);
        path.AddLine(31,20,29,11);
        path.AddLine(29,11,38,16);
        path.AddLine(38,16,44,10);
        path.AddLine(44,10,46,18);
        path.AddBezier(46,18,64,22,69,45,64,62);
        shape(path);
        gd::SolidBrush eye(white ? black : paper);
        g.FillEllipse(&eye,31,24,5,5);
        line(21,39,22,38);
        g.DrawBezier(&detail,47,23,58,30,61,45,59,56);
        break;
    }
    case Kind::Bishop:
        circle(42,15,5);
        path.AddBezier(21,62,22,55,32,53,32,47);
        path.AddBezier(32,47,18,35,36,23,42,18);
        path.AddBezier(42,18,48,23,66,35,52,47);
        path.AddBezier(52,47,52,53,62,55,63,62);
        shape(path);
        line(51,27,41,38);
        line(33,46,51,46);
        line(33,51,51,51);
        break;
    case Kind::Queen:
        path.AddLine(22,61,25,48);
        path.AddLine(25,48,15,24);
        path.AddLine(15,24,31,37);
        path.AddLine(31,37,27,17);
        path.AddLine(27,17,39,35);
        path.AddLine(39,35,42,13);
        path.AddLine(42,13,45,35);
        path.AddLine(45,35,57,17);
        path.AddLine(57,17,53,37);
        path.AddLine(53,37,69,24);
        path.AddLine(69,24,59,48);
        path.AddLine(59,48,62,61);
        shape(path);
        circle(15,24,4); circle(27,17,4); circle(42,13,4);
        circle(57,17,4); circle(69,24,4);
        g.DrawBezier(&detail,26,46,35,42,49,42,58,46);
        line(28,52,56,52);
        break;
    case Kind::King:
        edge.SetWidth(4.f);
        g.DrawLine(&edge,42,7,42,24);
        g.DrawLine(&edge,34,14,50,14);
        edge.SetWidth(2.6f);
        path.AddBezier(22,61,32,47,13,46,16,32);
        path.AddBezier(16,32,17,24,27,21,35,29);
        path.AddBezier(35,29,34,19,50,19,49,29);
        path.AddBezier(49,29,57,21,67,24,68,32);
        path.AddBezier(68,32,71,46,52,47,62,61);
        shape(path);
        g.DrawBezier(&detail,35,29,37,32,42,39,42,44);
        g.DrawBezier(&detail,49,29,47,32,42,39,42,44);
        g.DrawBezier(&detail,25,48,34,43,50,43,59,48);
        line(28,54,56,54);
        break;
    case Kind::None: break;
    }
    int x=p.kind==Kind::Pawn ? 21 : 16;
    gd::GraphicsPath base;
    base.AddBezier(x,69,x,64,x+2,60,x+6,60);
    base.AddLine(x+6,60,78-x,60);
    base.AddBezier(78-x,60,82-x,60,84-x,64,84-x,69);
    shape(base);
    if (!white) line(x+6,62,78-x,62);
    g.Restore(state);
}

enum Action { Local, Computer, Flip, Save, Load, Restart, Count };
const RectF controls[] = {
    {748,143,139,44},{893,143,139,44},{748,547,284,43},
    {748,600,137,43},{895,600,137,43},{748,657,284,49}
};
const wchar_t* captions[] = {L"本地双人",L"人机对战",L"翻转棋盘",L"保存棋局",L"读取棋局",L"开始新局"};
const RectF historyBox(748,318,284,210);

struct Table {
    Game game;
    std::mt19937 rng{std::random_device{}()};
    bool cpu = false, flipped = false, dirty = false, aborted = false;
    Square selected, pending, hover, drag;
    int mouseX = 0, mouseY = 0;
    std::vector<Square> targets;
    int scroll = 0, hot = -1;
    wstring notice;
    float scale = 1, dx = 0, dy = 0;

    bool active() const {
        if (aborted) return false;
        GameStatus s = game.getStatus();
        return s == GameStatus::Playing || s == GameStatus::Check;
    }
    bool thinking() const {
        return cpu && game.getCurrentPlayer() == Color::Black && active();
    }
    Square squareAt(int x, int y) const {
        if (x<left || y<top || x>=left+8*cell || y>=top+8*cell) return {};
        int f=(x-left)/cell, r=(y-top)/cell;
        return flipped ? Square{7-f,r} : Square{f,7-r};
    }
    void clearSelection() {
        selected = pending = Square{};
        targets.clear();
    }
    bool legal(Square s) const {
        return std::find(targets.begin(),targets.end(),s) != targets.end();
    }
    void submit(Move m) {
        if (game.tryMove(m.from,m.to,m.promotion)) {
            dirty = true;
            scroll = 0;
            notice.clear();
        } else notice = L"该走法无效";
        clearSelection();
    }
    void play(Square s) {
        if (!s.inside() || !active() || thinking()) return;
        notice.clear();
        if (legal(s)) {
            if (game.position().board.at(selected).kind == Kind::Pawn && (s.rank==0 || s.rank==7))
                pending = s;
            else submit({selected,s});
        } else {
            bool deselect = s == selected;
            clearSelection();
            if (!deselect) {
                targets = game.getLegalMoves(s.file,s.rank);
                if (!targets.empty()) selected = s;
            }
        }
    }
    void reply() {
        if (!thinking()) return;
        Move move;
        if (chooseCpuMove(game,move,rng)) submit(move);
        else { aborted = true; notice = L"电脑选步失败，本局已终止，请开始新局"; clearSelection(); }
    }
    void action(HWND window, int id) {
        if ((id==Local && !cpu) || (id==Computer && cpu)) return;
        if (id==Flip) { flipped=!flipped; return; }
        if (id==Save) {
            if (GetFileAttributesA(slot.c_str())!=INVALID_FILE_ATTRIBUTES &&
                MessageBoxW(window,L"覆盖 saves/chess_gui.sav 中的棋局？",L"保存棋局",MB_YESNO|MB_DEFBUTTON2)!=IDYES) return;
            if (saves::ensureDirectory() && game.save(slot)) { dirty=false; notice=L"棋局已保存"; }
            else notice=L"保存失败";
            return;
        }
        if (dirty && MessageBoxW(window,L"放弃未保存的棋局并继续？",L"国际象棋",MB_YESNO|MB_DEFBUTTON2)!=IDYES) return;
        if (id==Load) {
            if (!game.load(slot)) { notice=L"请检查 saves/chess_gui.sav"; return; }
            notice=L"已读取棋局";
        } else {
            if (id!=Restart) cpu = id==Computer;
            game.reset();
            notice.clear();
        }
        dirty=false;
        aborted=false;
        scroll=0;
        clearSelection();
    }

    void board(Graphics& g, GameStatus status) {
        Color turn=game.getCurrentPlayer();
        Square check;
        if (status==GameStatus::Check || status==GameStatus::WhiteWin || status==GameStatus::BlackWin)
            check=game.position().board.kingOf(turn);
        Move last=game.plies() ? game.getHistory().back() : Move{};
        for (int row=0; row<8; ++row) for (int col=0; col<8; ++col) {
            int x=left+cell*col, y=top+cell*row;
            Square s=squareAt(x,y);
            RectF r(x,y,cell,cell);
            Piece p=game.position().board.at(s);
            bool light=(row+col)%2==0;
            Ink tile=light ? Ink(240,220,187) : Ink(176,130,95);
            if (s==last.from || s==last.to) tile=light ? Ink(230,231,146) : Ink(183,184,85);
            if (s==selected) tile=Ink(148,182,110);
            if (s==check) tile=Ink(226,105,86);
            g.SetSmoothingMode(gd::SmoothingModeNone);
            fill(g,r,tile);
            g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
            if (s==hover && !pending.inside()) fill(g,r,Ink(32,255,255,255));
            if (legal(s)) {
                gd::SolidBrush dot(Ink(110,42,65,42));
                gd::Pen ring(Ink(135,59,84,47),5.f);
                if (p.empty()) g.FillEllipse(&dot,x+31,y+31,22,22);
                else g.DrawEllipse(&ring,x+4,y+4,76,76);
            }
            if (s!=drag || hover==drag) piece(g,r,p);
            Ink coord=light ? Ink(140,95,62) : Ink(255,233,201);
            if (!col) label(g,{float(x),float(y),14,18},std::to_wstring(s.rank+1),13,coord,true);
            if (row==7) label(g,{float(x+70),float(y+65),14,18},wstring(1,L'a'+s.file),13,coord,true);
        }
        for (int i=0;i<2;++i) {
            float y=i ? 726 : 0;
            Color side=(i!=flipped) ? Color::White : Color::Black;
            bool current=turn==side && active();
            fill(g,{26,y+9,36,36},Ink(171,174,169),8);
            piece(g,{26,y+9,36,36},{Kind::King,side});
            wstring name=side==Color::White ? (cpu ? L"白方   ·   你" : L"白方") : (cpu ? L"黑方   ·   电脑" : L"黑方");
            label(g,{70,y,260,54},name,18,current ? green : paper,true,ui,gd::StringAlignmentNear);
            if (current) label(g,{580,y,120,54},L"●   正在走棋",15,green,false,ui,gd::StringAlignmentFar);
        }
    }

    // 从最新一行向前滚动。自定义黑方先行的存档留空第一行白方栏。
    int lead() const {
        return (game.getCurrentPlayer()==Color::Black) ^ int(game.plies()%2);
    }
    int rows() const { return game.plies() ? (int(game.plies())+lead()+1)/2 : 0; }
    void history(Graphics& g) {
        label(g,{748,268,65,44},L"棋谱",18,paper,true,ui,gd::StringAlignmentNear);
        label(g,{830,268,202,44},std::to_wstring(game.plies())+L" 步",15,muted,false,ui,gd::StringAlignmentFar);
        fill(g,historyBox,dark,9);
        if (!game.plies()) {
            piece(g,{863,361,54,54},{Kind::Knight,Color::White});
            label(g,{748,427,284,32},L"选择一枚白棋开始对局",16,muted);
            return;
        }
        int start=std::max(0,rows()-6-scroll);
        int first=game.position().fullmoveNumber-(int(game.plies())+lead())/2;
        for (int i=start;i<std::min(rows(),start+6);++i) {
            float y=318+(i-start)*35;
            label(g,{748,y,58,35},std::to_wstring(first+i)+L".",15,muted);
            for (int col=0;col<2;++col) {
                int n=2*i+col-lead();
                if (n<0 || n>=int(game.plies())) continue;
                std::string move=notation::text(game.getHistory()[n]);
                RectF box(807+col*108,y+2,105,31);
                bool latest=n+1==int(game.plies());
                if (latest) fill(g,box,Ink(56,76,58),6);
                label(g,box,wstring(move.begin(),move.end()),18,latest ? green : paper,false,L"Consolas");
            }
        }
        if (rows()>6) {
            float h=210.f*6/rows();
            fill(g,{1026,318+(210-h)*start/(rows()-6),3,h},muted);
        }
    }
    void draw(Graphics& g) {
        g.Clear(dark);
        g.TranslateTransform(dx,dy);
        g.ScaleTransform(scale,scale);
        g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(gd::TextRenderingHintAntiAliasGridFit);
        GameStatus status=game.getStatus();
        board(g,status);
        fill(g,{728,54,324,672},panel,16);
        piece(g,{746,73,50,50},{Kind::Knight,Color::White});
        label(g,{808,71,210,53},L"国际象棋",26,paper,true,ui,gd::StringAlignmentNear);
        for (int i=0;i<Count;++i) {
            bool chosen=i==(cpu ? Computer : Local);
            Ink bg=i==Restart ? green : chosen ? Ink(61,83,65) : button;
            fill(g,controls[i],bg,8);
            if (hot==i) fill(g,controls[i],Ink(28,255,255,255),8);
            label(g,controls[i],captions[i],17,i==Restart ? dark : chosen ? green : paper,true);
        }
        wstring info=game.getCurrentPlayer()==Color::White ? L"白方走棋" : L"黑方走棋";
        if (thinking()) info=L"电脑思考中…";
        if (status==GameStatus::Check) info+=L"   ·   将军";
        if (status==GameStatus::WhiteWin) info=L"将死   ·   白方胜";
        if (status==GameStatus::BlackWin) info=L"将死   ·   黑方胜";
        if (status==GameStatus::Draw) info=L"和棋";
        label(g,{748,201,284,37},info,21,green,true);
        wstring hint=cpu ? L"你执白棋，电脑执黑棋" : L"点击或拖动棋子走棋";
        if (selected.inside()) hint=L"已选 "+wstring(1,L'a'+selected.file)+std::to_wstring(selected.rank+1)+L"   ·   选择目标格";
        if (!active()) hint=L"对局结束";
        label(g,{742,239,296,25},notice.empty() ? hint : notice,14,muted);
        history(g);
        if (drag.inside() && hover!=drag)
            piece(g,{mouseX-42.f,mouseY-42.f,cell,cell},game.position().board.at(drag));
        if (pending.inside()) {
            fill(g,{left,top,672,672},Ink(140,0,0,0));
            fill(g,{174,304,380,168},panel,15);
            label(g,{174,311,380,48},L"选择升变棋子",20,paper,true);
            for (int i=0;i<4;++i) {
                RectF r(194+i*86,368,82,82);
                fill(g,r,Ink(220,198,165),8);
                piece(g,r,{promotions[i],game.getCurrentPlayer()});
            }
        }
    }
};

LRESULT CALLBACK events(HWND w, UINT msg, WPARAM key, LPARAM data) {
    static Table table;
    Square& drag=table.drag;
    auto refresh=[&]() {
        InvalidateRect(w,nullptr,FALSE);
        if (table.thinking()) SetTimer(w,1,400,nullptr);
    };
    int x=int((GET_X_LPARAM(data)-table.dx)/table.scale);
    int y=int((GET_Y_LPARAM(data)-table.dy)/table.scale);
    Square s=table.squareAt(x,y);
    int id=-1;
    for (int i=0;i<Count;++i) if (controls[i].Contains(x,y)) id=i;
    switch (msg) {
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO*>(data)->ptMinTrackSize={690,510};
        return 0;
    case WM_SIZE: {
        int a=LOWORD(data), b=HIWORD(data);
        if (a && b) {
            table.scale=std::min(float(a)/width,float(b)/height);
            table.dx=(a-width*table.scale)/2;
            table.dy=(b-height*table.scale)/2;
        }
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(w,&ps);
        RECT r;
        GetClientRect(w,&r);
        gd::Bitmap buffer(r.right,r.bottom);
        { Graphics canvas(&buffer); table.draw(canvas); }
        Graphics(dc).DrawImage(&buffer,0,0);
        EndPaint(w,&ps);
        return 0;
    }
    case WM_MOUSEMOVE:
        table.mouseX=x;
        table.mouseY=y;
        if (drag.inside() || s!=table.hover || id!=table.hot) {
            table.hover=s;
            table.hot=id;
            InvalidateRect(w,nullptr,FALSE);
        }
        SetCursor(LoadCursor(nullptr,(id>=0 || s.inside()) ? IDC_HAND : IDC_ARROW));
        return 0;
    case WM_LBUTTONDOWN:
        if (table.pending.inside()) {
            for (int i=0;i<4;++i)
                if (RectF(194+i*86,368,82,82).Contains(x,y))
                    table.submit({table.selected,table.pending,promotions[i]});
        } else if (id>=0) {
            KillTimer(w,1);
            table.action(w,id);
        } else if (s.inside() && !table.thinking()) {
            table.play(s);
            if (s==table.selected) { drag=s; SetCapture(w); }
        } else return 0;
        refresh();
        return 0;
    case WM_LBUTTONUP:
        if (drag.inside()) {
            if (s!=drag && table.legal(s)) table.play(s);
            ReleaseCapture();
            refresh();
        }
        return 0;
    case WM_CAPTURECHANGED:
        drag={};
        InvalidateRect(w,nullptr,FALSE);
        return 0;
    case WM_RBUTTONDOWN:
    case WM_KEYDOWN:
        if (msg==WM_RBUTTONDOWN || key==VK_ESCAPE) {
            if (drag.inside()) ReleaseCapture();
            table.clearSelection();
            InvalidateRect(w,nullptr,FALSE);
        }
        return 0;
    case WM_MOUSEWHEEL:
        table.scroll=std::max(0,std::min(table.rows()-6,table.scroll+GET_WHEEL_DELTA_WPARAM(key)/120));
        InvalidateRect(w,nullptr,FALSE);
        return 0;
    case WM_TIMER:
        KillTimer(w,1);
        table.reply();
        InvalidateRect(w,nullptr,FALSE);
        return 0;
    case WM_CLOSE:
        KillTimer(w,1);
        if (table.dirty && MessageBoxW(w,L"退出并放弃未保存的棋局？",L"国际象棋",MB_YESNO|MB_DEFBUTTON2)!=IDYES) {
            refresh();
            return 0;
        }
        DestroyWindow(w);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w,msg,key,data);
}
} // namespace

int runGui() {
    SetProcessDPIAware();
    gd::GdiplusStartupInput input;
    ULONG_PTR token;
    if (gd::GdiplusStartup(&token,&input,nullptr)!=gd::Ok) return 1;
    WNDCLASSW wc={};
    wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpfnWndProc=events;
    wc.lpszClassName=L"LocalChess";
    wc.style=CS_HREDRAW|CS_VREDRAW;
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    RegisterClassW(&wc);
    RECT area;
    SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    float k=std::min((area.right-area.left)*0.9f/width,(area.bottom-area.top)*0.88f/height);
    int a=int(width*k), b=int(height*k)+38;
    HWND w=CreateWindowW(wc.lpszClassName,L"国际象棋",WS_OVERLAPPEDWINDOW,
        (area.left+area.right-a)/2,(area.top+area.bottom-b)/2,a,b,nullptr,nullptr,wc.hInstance,nullptr);
    if (w) {
        ShowWindow(w,SW_SHOW);
        MSG msg;
        while (GetMessageW(&msg,nullptr,0,0)>0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    gd::GdiplusShutdown(token);
    return w ? 0 : 1;
}
#endif
