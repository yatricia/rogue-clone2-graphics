/*
 * curses.c
 *
 * This source herein may be modified and/or distributed by anybody who
 * so desires, with the following restrictions:
 *    1.)  No portion of this notice shall be removed.
 *    2.)  Credit shall not be taken for the creation of this source.
 *    3.)  This code is not to be traded, sold, or used for personal
 *         gain or profit.
 *
 */

#include <stdio.h>
#include "rogue.h"

extern HWND hWnd;
extern LOGFONT lf;
extern int iPoint;
extern int reset;
extern short cur_room;

#ifdef CURSES

/* The following is a curses emulation package suitable for the rogue program
 * in which it is included.  No other suitability is claimed or suspected.
 * Only those routines currently needed by this rogue program are included.
 * This is being provided for those systems that don't have a suitable
 * curses package and want to run this rogue program.
 *
 * Compile the entire program with -DCURSES to incorporate this package.
 *
 * The following is NOT supported:
 *   "%D", "%B", "%n", or "%>" inside a cursor motion (cm) termcap string.
 *   Terminals in which the cursor motion addresses the row differently from
 *       the column, as in ":cm=\E%2,%3" or ":cm=\EY%+x;%+y"
 *   Termcap database stored in the TERMCAP environ variable as returned
 *       from md_getenv().  Only the termcap file name can be stored there.
 *       See the comments for md_getenv() in machdep.c.
 *   Terminals without non-destructive backspace.  Backspace (^H) is used
 *       for cursor motion regardless of any termcap entries.
 *   The ":tc=" termcap entry is ignored.
 *
 * Suggestions:
 *   Use line-feed as your termcap "do" entry: ":do=^J", ":do=\012" or
 *      ":do=\n"  This will help cursor motion optimization.  If line-feed
 *      won't work, then a short escape sequence will do.  Same goes for "up"
 */

#ifndef MSDOS
boolean tc_tname();
#endif

#define BS 010
#define LF 012
#define CR 015
#define ESC '\033'
#define TAB '\011'

#ifdef COLOR
#define STANDOUT  0x0800
#define BASECOLOR 0x0700
#define ALLCOLOR  0x0f00
#define NOCOLOR   0x00ff
#else
#ifdef JAPAN
#define ST_MASK 0x100	/* by Yasha */
#else
#define ST_MASK 0x80
#endif	/* JAPAN */
#endif	/* COLOR */
#define BUFLEN 256

/*#ifdef COLOR*/
#if defined(COLOR) || defined(JAPAN)	/* short when kanji by Yasha */
short terminal[DROWS][DCOLS];
short buffer[DROWS][DCOLS];
#else
char terminal[DROWS][DCOLS];
char buffer[DROWS][DCOLS];
#endif

/* windows */
short map_buffer[DROWS][DCOLS];	/* 文章の下に隠れたものも含むマップのマス。0なら何もない */
static char ground_buffer[DROWS][DCOLS];	/* プレイヤーが見た地形。絵の透けるところに描く。0なら不明 */
static short text_right = 0;	/* popup_text()の間は TEXT_RIGHT */

/* マップの画面なら1、ヘルプやスコアなど文章だけの画面なら0 */
boolean map_screen = 0;

/* slide_attack()の間、(slide_row,slide_col)の絵を(slide_x,slide_y)ドットずらして
 * 描き、元のマスにはslide_underを描く。slide_rowが0なら何もしない。
 */
static short slide_row = 0, slide_col, slide_under;
static int slide_x, slide_y;

#ifndef MSDOS
char *tc_file;
#endif

#ifndef MSDOS
char cm_esc[16], cm_sep[16], cm_end[16];
boolean cm_reverse = 0;
boolean cm_two = 0;
boolean cm_three = 0;
boolean cm_char = 0;
short cm_inc = 0;
#endif

boolean screen_dirty;
boolean lines_dirty[DROWS];
#ifdef COLOR
short buf_attr = 0;
short term_attr = 0;
extern boolean do_color;
#else
boolean buf_stand_out = 0;
boolean term_stand_out = 0;
#endif

int LINES = DROWS, COLS = DCOLS;
WINDOW scr_buf;
WINDOW *curscr = &scr_buf;

#ifdef MSDOS
char *SO = "\033[7m";
char *SE = "\033[m";
#else
char *CL = (char *) 0;
char *CM = (char *) 0;
char *UC = (char *) 0;
char *DO = (char *) 0;
char *VS = "";
char *VE = "";
char *TI = "";
char *TE = "";
char *SO = "";
char *SE = "";
char *TC = (char *) 0;		/* by Yasha */
#endif

short cur_row, cur_col;

void initscr()
{
#ifndef MSDOS
	get_term_info();
#endif
	clear();
#ifdef MSDOS
	putstr(cursor_off);
#else
	putstr(TI);
	putstr(VS);
#endif
}

void endwin()
{
#ifdef COLOR
	putstr("\033[m");
	term_attr = 0;
#endif
#ifdef MSDOS
	putstr(cursor_on);
#else
	putstr(TE);
	putstr(VE);
#endif
	md_cbreak_no_echo_nonl(0);
}

#ifdef COLOR
void repaint_screen()
{
	register col, row;
	short ch;

	for (row = MIN_ROW; row < DROWS - 1; row++)
		for (col = 0; col < DCOLS; col++)
			if ((ch = mvinch(row, col)) != ' ')
				mvaddch(row, col, colored(ch));
	refresh();
}
#endif

void move(row, col)
short row, col;
{
	curscr->_cury = row;
	curscr->_curx = col;
	screen_dirty = 1;
}

void mvaddstr(row, col, str)
short row, col;
char *str;
{
	move(row, col);
	addstr(str);
}

void addstr(str)
register char *str;
{
	while (*str) {
/*		addch((int) *str++);*/
		addch(((unsigned int) *str++) & 0xff);
	}
}

/* windows */
/* マスに描いたものが地形なら覚えておく。上に品物やモンスターが来ても消えない */
void remember_ground(short row,short col,int ch)
{
	/* 品物に化けたモンスターや幻覚も'%'になるので、本物の階段だけにする */
	if(ch == '%' && !(dungeon[row][col] & STAIRS)) return;

	switch(ch)
	{
	case '.': case '#': case '+': case '-': case '|': case '%': case '^':
		ground_buffer[row][col] = (char)ch;
	}
}

/* 階が変わったときに、覚えた地形を忘れる */
void clear_ground()
{
	memset(ground_buffer,0,sizeof(ground_buffer));
}

/* 絵の透けるところの、いちばん下に敷くもの。部屋の床は、今いる部屋か隣のマスだけに敷く。
 * 離れた部屋に残る品物や階段、水薬で感知したものなどの下は、空白(黒)にする。
 * 通路は離れても消えないので、見たことがあればそのまま敷く。
 */
static int base_tile(short row,short col)
{
	boolean lit = rogue_is_around(row,col) ||
		(cur_room >= 0 && get_room_number(row,col) == cur_room && !(rooms[cur_room].is_room & R_MAZE));

	if((dungeon[row][col] & (TUNNEL|HIDDEN)) == TUNNEL && (lit || ground_buffer[row][col])) return '#';
	return lit ? '.' : ' ';
}

/* 絵の透けるところに描く地形。0なら、base_tile()だけを敷く。
 * 怪物の下の階段とわなは、見たことがあっても描かない。元の版では怪物に隠れて見えないため。
 */
static int ground_tile(short row,short col)
{
	int ch = map_buffer[row][col] & NOCOLOR;
	int ground = ground_buffer[row][col];

	if(ch >= 'A' && ch <= 'Z' && (ground == '%' || ground == '^')) return 0;
	return ground;
}

#ifdef COLOR
void addch(ch)
register int ch;
{
	register short row, col;

	if (ch == '\t') {
		col = curscr->_curx % 8;
		while (col++ != 8)
			addch(' ');
		return;
	}
	row = curscr->_cury;
	col = curscr->_curx++;
	if (buf_attr) {
		ch |= buf_attr;
	}
	if (!do_color) {
		ch &= ~BASECOLOR;
	}
	if (ch & TILE_FLAG) {
		map_buffer[row][col] = (short) ch;
		map_screen = 1;
		remember_ground(row, col, ch & NOCOLOR);
	} else {
		ch |= TEXT_FLAG | text_right;
	}
	buffer[row][col] = (short) ch;
	lines_dirty[row] = 1;
	screen_dirty = 1;
}
#else
void addch(ch)
register int ch;
{
	register short row, col;

	if (ch == '\t') {
		col = curscr->_curx % 8;
		while (col++ != 8)
			addch(' ');
		return;
	}
	row = curscr->_cury;
	col = curscr->_curx++;
	if (buf_stand_out) {
		ch |= ST_MASK;
	}
#ifdef JAPAN
	buffer[row][col] = (short) ch;	/* by Yasha */
#else
	buffer[row][col] = (char) ch;
#endif
	lines_dirty[row] = 1;
	screen_dirty = 1;
}
#endif

void mvaddch(row, col, ch)
short row, col;
int ch;
{
	move(row, col);
	addch(ch);
}

#ifdef JAPAN
void touch(row, bcol, ecol)
register int row;
short bcol,ecol;
{
	register int i;

	for (i = bcol; i <= ecol; i++)
		terminal[row][i] = 0;
	lines_dirty[row] = 1;
}
#endif /*JAPAN*/

/* windows */
#define GAP 4	/* マップの下の区切りの余白 */

/* 画面全体の大きさ。x,yは半角文字の幅と高さ。
 * 幅をマップに合わせた16:9にする。文字がとても大きいときは、
 * 文章だけの画面(DCOLS×DROWS文字)が収まるところまで広げる。
 */
int screen_width(int x)
{
	return max(tile_size*DCOLS, x*DCOLS);
}

int screen_height(int y)
{
	return max(tile_size*DCOLS*9/16, y*DROWS);
}

#define BAR_HP 160	/* 体力のバーが、右端まで届く最大体力 */

/* rcの左端から、最大体力に応じた長さのバーを描く。残りの体力が緑、減った分が赤。
 * 最大体力がBAR_HPを超えたら長さは変えず、緑と赤の割合だけを合わせる。
 * 白い文字を重ねるので、どちらも暗めの色にする。
 */
static void draw_hp_bar(HDC hDC,RECT *rc)
{
	HBRUSH hBrush;
	RECT bar = *rc;
	int most = max(rogue.hp_max,1);
	int hp = min(max(rogue.hp_current,0),most);
	int len = (rc->right-rc->left)*min(most,BAR_HP)/BAR_HP;

	bar.right = bar.left+len*hp/most;
	hBrush = CreateSolidBrush(RGB(0,128,0));
	FillRect(hDC,&bar,hBrush);
	DeleteObject(hBrush);

	bar.left = bar.right;
	bar.right = rc->left+len;
	hBrush = CreateSolidBrush(RGB(176,0,0));
	FillRect(hDC,&bar,hBrush);
	DeleteObject(hBrush);
}

/* ターンが進んでいることを示す印を、(left,top)から縦横sizeの中に描く。
 * 3×3のマスの外周を、明るいマスが1ターンに1つずつ時計回りに進む。
 */
static void draw_spinner(HDC hDC,int left,int top,int size)
{
	static const char col[8] = {0,1,2,2,2,1,0,0};
	static const char row[8] = {0,0,0,1,2,2,2,1};
	RECT rc;
	int i;
	int gap = max(size/8,1);
	int cell = max((size-gap*2)/3,1);

	/* 割り切れない分は、中央に寄せる */
	left += (size-cell*3-gap*2)/2;
	top  += (size-cell*3-gap*2)/2;

	for(i=0;i<8;i++)
	{
		rc.left = left+(cell+gap)*col[i]; rc.right  = rc.left+cell;
		rc.top  = top +(cell+gap)*row[i]; rc.bottom = rc.top+cell;
		FillRect(hDC,&rc,(HBRUSH)GetStockObject(i == turns%8 ? WHITE_BRUSH : DKGRAY_BRUSH));
	}
}

/* row行の文章のうち印がflagsのものを、0桁目の左上を(left,top)として描く */
static void draw_row(HDC hDC,int row,int flags,int left,int top,int x,int y)
{
	RECT rc;
	char str[2];
	int j,n,ch,attr;

	rc.top=top; rc.bottom=top+y;

	/* マップに重ねる文章は、先にまとめて下を消しておく(イタリック対応) */
	for(j=0;j<DCOLS && (flags & TEXT_RIGHT);j++)
		if((buffer[row][j] & (TEXT_FLAG|TEXT_RIGHT)) == flags)
		{
			rc.left=left+x*j; rc.right=rc.left+x;
			FillRect(hDC,&rc,(HBRUSH)GetStockObject(BLACK_BRUSH));
		}

	for(j=0;j<DCOLS;j++)
	{
		if((buffer[row][j] & (TEXT_FLAG|TEXT_RIGHT)) != flags) continue;

		ch   = buffer[row][j] & NOCOLOR;
		attr = (buffer[row][j] & ALLCOLOR) >> 8;
		n    = (IS_KANJI(ch) && j+1<DCOLS) ? 2 : 1;

		rc.left=left+x*j; rc.right=rc.left+x*n;

		// イタリック対応
		if(attr_bg[attr])
		{
			HBRUSH hBrush;

			hBrush=CreateSolidBrush(attr_bg[attr]);
			FillRect(hDC,&rc,hBrush);
			DeleteObject(hBrush);
		}

		str[0] = (char)ch;
		if(n == 2) str[1] = (char)buffer[row][++j];

		SetTextColor(hDC,attr_fg[attr]);
		TextOut(hDC,rc.left,top,str,n);
	}
}

void refresh()
{
	/* Windows */
	int x,y;			/* 半角文字の幅と高さ */
	int width,height;	/* 画面全体の大きさ */
	int left,top;
	int base;
	int line;			/* 絵の付いた一覧の1行の高さ */
	char ask[DCOLS+1];

	HDC hDC,hWndDC;
	HBITMAP hBmp,hBmpOld;
	HFONT hFont,hFontOld;
	TEXTMETRIC tm;
	RECT rc;

	int i, j;
/*	short old_row, old_col;*/
/*#ifdef COLOR*/
#if defined(COLOR) || defined(JAPAN)	/* short when kanji by Yasha */
/*	register short *bp, *tp;*/
#else
	register char *bp, *tp;
#endif

	/* windows: 別のゲームを始めるために戻っている途中は、残りの処理を見せない */
	if (screen_dirty && !reset) {/*
		old_row = curscr->_cury;
		old_col = curscr->_curx;
		for (i = 0; i < DROWS; i++) {
			if (lines_dirty[i]) {
				bp = buffer[i];
				tp = terminal[i];
				for (j = 0; j < DCOLS; j++) {
					if (*bp != *tp) {
						if (j!=cur_col || i!=cur_row)
							put_cursor(i, j);
						put_st_char(*tp++ = *bp++);
						cur_col++;
					} else {
						bp++;
						tp++;
					}
				}
				lines_dirty[i] = 0;
			}
		}
		put_cursor(old_row, old_col);
		screen_dirty = 0;
		fflush(stdout);*/

		/* windows */
		/* ちらつかないように、裏画面に全体を描いてから転送する */
		hWndDC = GetDC(hWnd);
		hDC = CreateCompatibleDC(hWndDC);

		hFont = CreateFontIndirect(&lf);
		hFontOld = (HFONT)SelectObject(hDC,hFont);

		GetTextMetrics(hDC,&tm);
		y = tm.tmHeight;
		x = tm.tmAveCharWidth;
		width = screen_width(x);
		height = screen_height(y);

		hBmp = CreateCompatibleBitmap(hWndDC,width,height);
		hBmpOld = (HBITMAP)SelectObject(hDC,hBmp);
		PatBlt(hDC,0,0,width,height,BLACKNESS);

		// イタリック対応
		SetBkMode(hDC,TRANSPARENT);

		if(map_screen)
		{
			/* 自分のいるマスの地形は、まだ見ていなくてもわかる */
			if(rogue.row >= MIN_ROW)
				ground_buffer[rogue.row][rogue.col] = (char)get_ground_char(rogue.row,rogue.col);

			/* 上端にマップ */
			left = (width-tile_size*DCOLS)/2;
			for(i=MIN_ROW;i<DROWS-1;i++)
				for(j=0;j<DCOLS;j++)
				{
					if(!map_buffer[i][j]) continue;

					base = base_tile((short)i,(short)j);
					if(base == '#' && !ground_buffer[i][j]) ground_buffer[i][j] = '#';
					draw_map_tile(hDC,left+tile_size*j,tile_size*(i-MIN_ROW),
						((i==slide_row && j==slide_col) ? slide_under : map_buffer[i][j]) & NOCOLOR,
						ground_tile((short)i,(short)j),base);
				}
			if(slide_row)
				draw_sprite(hDC,left+tile_size*slide_col+slide_x,tile_size*(slide_row-MIN_ROW)+slide_y,
					map_buffer[slide_row][slide_col] & NOCOLOR);

			/* その下に状態(最後の行)。文字が大きいと右半分まで届くので、全幅を使う */
			top = tile_size*(DROWS-2);
			SelectObject(hDC,GetStockObject(DKGRAY_BRUSH));
			PatBlt(hDC,0,top,width,1,PATCOPY);

			rc.left = 0; rc.right = width;
			rc.top = top+1; rc.bottom = top+GAP+y+GAP-1;

			/* 右端にターンの印。文字が大きくて状態と重なるなら出さない */
			left = width-GAP-y;
			if(left >= GAP+x*DCOLS)
			{
				draw_spinner(hDC,left,top+GAP,y);
				rc.right = left-GAP;	/* バーは印の手前まで */
			}

			/* 状態の背景に体力のバー */
			draw_hp_bar(hDC,&rc);

			/* 色の付いた文字(空腹など)は、バーの色に重なると読みにくいので、下を黒くする */
			for(j=0;j<DCOLS;j++)
				if(buffer[DROWS-1][j] & ALLCOLOR)
					PatBlt(hDC,GAP+x*j,top+GAP,x,y,BLACKNESS);

			draw_row(hDC,DROWS-1,TEXT_FLAG,GAP,top+GAP,x,y);

			/* 残りの左半分にメッセージと見えているもの、右半分に持ち物 */
			top += GAP+y+GAP-1;
			PatBlt(hDC,0,top,width,1,PATCOPY);
			PatBlt(hDC,width/2,top,1,height-top,PATCOPY);
			top += 1+GAP;

			/* 1行目は入力行として、メッセージの最後に出す */
			for(j=0;j<DCOLS;j++)
				ask[j] = (buffer[0][j] & TEXT_RIGHT) ? ' ' : (char)(buffer[0][j] & NOCOLOR);
			while(j>0 && ask[j-1] == ' ') j--;
			ask[j] = 0;

			rc.top = top; rc.bottom = height-GAP;
			rc.left = width/2+GAP*2; rc.right = width-GAP;
			draw_pack(hDC,&rc,x,y);

			/* 左半分のうち、下から1/3の行を見えているものに使う */
			line = max(y,tile_size);
			rc.top = rc.bottom - line*((rc.bottom-top)/line/3);
			rc.left = GAP; rc.right = width/2;
			PatBlt(hDC,0,rc.top-GAP,width/2,1,PATCOPY);
			draw_seen(hDC,&rc,x,y);

			rc.bottom = rc.top-GAP*2; rc.top = top;
			draw_messages(hDC,&rc,x,y,ask);

			/* 選ぶときの一覧などは、右上に重ねる */
			for(i=0;i<DROWS;i++)
				draw_row(hDC,i,TEXT_FLAG|TEXT_RIGHT,width-x*DCOLS,y*i,x,y);
		}
		else
		{
			/* 文章だけの画面は中央に置く */
			left = (width-x*DCOLS)/2;
			top = (height-y*DROWS)/2;
			for(i=0;i<DROWS;i++)
				draw_row(hDC,i,TEXT_FLAG,left,top+y*i,x,y);
		}

		BitBlt(hWndDC,0,0,width,height,hDC,0,0,SRCCOPY);

		SelectObject(hDC,hFontOld);
		SelectObject(hDC,hBmpOld);
		DeleteObject(hFont);
		DeleteObject(hBmp);
		DeleteDC(hDC);
		ReleaseDC(hWnd,hWndDC);
		screen_dirty = 0;
	}
}

/* windows */
void refreshw()
{
	screen_dirty = 1;
	refresh();
}

/* アニメーションの間に押されたキーとクリックを捨てる */
static void drop_input()
{
	MSG msg;

	while(PeekMessage(&msg,NULL,WM_KEYFIRST,WM_KEYLAST,PM_REMOVE)) ;
	while(PeekMessage(&msg,NULL,WM_LBUTTONDOWN,WM_LBUTTONDOWN,PM_REMOVE)) ;	/* クリックはスペースの代わり */
}

#define SLIDE_MS 120	/* 攻撃の動きにかける時間(ミリ秒) */

/* 攻撃の動き。(row,col)の絵を、隣の(to_row,to_col)の方へ半マス動かして戻す。
 * underは、絵の下にあるものの文字。0なら、止まっているときに透けて見える地形だけを描き、
 * 下に品物や階段、わながあってもわからないようにする。その間に押されたキーは捨てる。
 */
void slide_attack(short row,short col,short to_row,short to_col,short under)
{
	DWORD start,t;
	int n;

	if(reset) return;	/* セーブデータを読み込むところに戻っている途中 */

	if(!under) under = (short)ground_tile(row,col);
	if(!under) under = (short)base_tile(row,col);

	slide_row = row;
	slide_col = col;
	slide_under = (under & NOCOLOR) == '+' ? '.' : under;	/* draw_map_tile()と同じく、ドアは床にする */

	start = GetTickCount();
	while((t = GetTickCount()-start) < SLIDE_MS)
	{
		n = tile_size*(int)(t < SLIDE_MS/2 ? t : SLIDE_MS-t)/SLIDE_MS;
		slide_x = (to_col-col)*n;
		slide_y = (to_row-row)*n;
		refreshw();
		Sleep(10);
	}

	slide_row = 0;
	refreshw();
	drop_input();
}

#define FLY_MS 20	/* 飛んでいる物を1マスごとに見せる時間(ミリ秒) */

/* 飛んでいる物を1マス描くたびに呼ぶ。画面に出して、見えるように少し待つ。
 * その間に押されたキーは捨てる。
 */
void show_flying()
{
	refresh();
	if(reset) return;	/* slide_attack()と同じ */

	Sleep(FLY_MS);
	drop_input();
}

#define HELPLESS_MS 150	/* 動けない間の1ターンごとに待つ時間(ミリ秒) */

/* 眠りや凍結、気絶で動けない間、怪物が1ターン動くたびに呼ぶ。画面に出して、
 * 見えるように少し待つ。その間に押されたキーは捨てる。
 */
void show_helpless()
{
	refresh();
	if(reset) return;	/* slide_attack()と同じ */

	Sleep(HELPLESS_MS);
	drop_input();
}


void wrefresh(scr)
WINDOW *scr;
{
	short i;
	register short col;
/*#ifdef COLOR*/
#if defined(COLOR) || defined(JAPAN)	/* short when kanji by Yasha */
	register short *p;
#else
	register char *p;
#endif

#ifdef MSDOS
	putstr("\033[2J");	/* clear screen */
#else
	putstr(CL);
#endif
	cur_row = cur_col = 0;

	for (i = 0; i < DROWS; i++) {
		p = buffer[i];
		col = 0;
		while (col < DCOLS) {
			while ((col < DCOLS) && (p[col] == ' ')) {
				col++;
			}
			if (col < DCOLS) {
				put_cursor(i, col);
			}
			while ((col < DCOLS) && (p[col] != ' ')) {
/*				put_st_char((int) p[col++]);*/
				put_st_char((unsigned char) p[col++]);
				cur_col++;
			}
		}
	}
	put_cursor(curscr->_cury, curscr->_curx);
	fflush(stdout);
#ifndef MSDOS
	scr = scr;		/* make lint happy */
#endif
}

int mvinch(row, col)
register short row, col;
{
	move(row, col);
#ifdef COLOR
	return((int) buffer[row][col] & NOCOLOR);
#else
	return((int) buffer[row][col]);
#endif
}

void clear()
{
#ifdef MSDOS
	putstr("\033[2J");	/* clear screen */
#else
	putstr(CL);
#endif
	fflush(stdout);
	cur_row = cur_col = 0;
	move(0, 0);
	clear_buffers();

	InvalidateRect(hWnd,0,0); /* Windows: 全体を描き直すので、背景は消さない */
}

void clrtoeol()
{
	register short row, col;

	row = curscr->_cury;

	for (col = curscr->_curx; col < DCOLS; col++) {
		buffer[row][col] = ' ' | TEXT_FLAG | text_right;
	}
	lines_dirty[row] = 1;
}

/* windows */
/* onの間に書いた文章は、画面の右端に寄せてマップの上に重ねる */
void popup_text(on)
boolean on;
{
	text_right = on ? TEXT_RIGHT : 0;
}

#ifdef COLOR
void color(col)
short col;
{
	buf_attr = (col << 8);
}

void standout()
{
	buf_attr |= STANDOUT;
}

void standend()
{
	buf_attr = 0;
}
#else
void standout()
{
	buf_stand_out = 1;
}

void standend()
{
	buf_stand_out = 0;
}
#endif

#ifndef MSDOS
void crmode()
{
	md_cbreak_no_echo_nonl(1);
}
#endif

#ifndef MSDOS
void noecho()
{
	/* crmode() takes care of this */
}
#endif

#ifndef MSDOS
void nonl()
{
	/* crmode() takes care of this */
}
#endif

void clear_buffers()
{
	int i, j;
/*#ifdef COLOR*/
#if defined(COLOR) || defined(JAPAN)	/* short when kanji by Yasha */
	register short *bufp, *termp;
#else
	register char *bufp, *termp;
#endif

	screen_dirty = 0;
	map_screen = 0;

	for (i = 0; i < DROWS; i++) {
		lines_dirty[i] = 0;
		bufp = buffer[i];
		termp = terminal[i];
		for (j = 0; j < DCOLS; j++) {
			*bufp++ = *termp++ = ' ';
			map_buffer[i][j] = 0;
		}
	}
}

#ifdef MSDOS
void put_cursor(row, col)
short row, col;
{
	register char *p;
	char buf[10];

	if (row == cur_row && col == cur_col)
		return;

	cur_row = row++;
	cur_col = col++;
	p = buf;
	*p++ = ESC;
	*p++ = '[';
	if (row >= 10)
		*p++ = row / 10 + '0';
	*p++ = row % 10 + '0';
	*p++ = ';';
	if (col >= 10)
		*p++ = col / 10 + '0';
	*p++ = col % 10 + '0';
	*p++ = 'H';
	*p = 0;
	putstr(buf);
}
#else
void put_cursor(row, col)
register short row, col;
{
	register i, rdif, cdif;
	short ch, t;

	rdif = (row > cur_row) ? row - cur_row : cur_row - row;
	cdif = (col > cur_col) ? col - cur_col : cur_col - col;

	if (((row > cur_row) && DO) || ((cur_row > row) && UC)) {
		if ((rdif < 4) && (cdif < 4)) {
			for (i = 0; i < rdif; i++) {
				putstr((row < cur_row) ? UC : DO);
			}
			cur_row = row;
			if (col == cur_col) {
				return;
			}
		}
	}
	if (row == cur_row) {
		if (cdif <= 6) {
		for (i = 0; i < cdif; i++) {
				ch = (col < cur_col) ? BS :
						terminal[row][cur_col + i];
				put_st_char((int) ch);
			}
			cur_row = row;
			cur_col = col;
			return;
		}
	}
	cur_row = row;
	cur_col = col;

	row += cm_inc;
	col += cm_inc;

	if (cm_reverse) {
		t = row;
		row = col;
		col = t;
	}
	putstr(cm_esc);
	if (cm_two) {
		putchar(row / 10 + '0');
		putchar(row % 10 + '0');
		putstr(cm_sep);
		putchar(col / 10 + '0');
		putchar(col % 10 + '0');
	} else if (cm_three) {
		putchar(row / 100 + '0');
		putchar(row / 10 % 10 + '0');
		putchar(row % 10 + '0');
		putstr(cm_sep);
		putchar(col / 100 + '0');
		putchar(col / 10 % 10 + '0');
		putchar(col % 10 + '0');
	} else if (cm_char) {
		putchar(row);
		putstr(cm_sep);
		putchar(col);
	} else {
		if (row >= 10)
			putchar(row / 10 + '0');
		putchar(row % 10 + '0');
		putstr(cm_sep);
		if (col >= 10)
			putchar(col / 10 + '0');
		putchar(col % 10 + '0');
	}
	putstr(cm_end);
}
#endif

#ifdef COLOR
void put_st_char(ch)
register int ch;
{
	register int m;
#ifdef HUMAN
	static char *cstr[] = {
		"\033[m",     "\033[32m",   "\033[32m",   "\033[36m",
		"\033[31m",   "\033[37m",   "\033[31m",   "",
		"\033[7m",    "\033[32;7m", "\033[32;7m", "\033[36;7m",
		"\033[31;7m", "\033[37;7m", "\033[31;7m"
	};
#else
	static char *cstr[] = {
		"\033[m",     "\033[31m",   "\033[32m",   "\033[33m",
		"\033[34m",   "\033[35m",   "\033[36m",   "",
		"\033[7m",    "\033[31;7m", "\033[32;7m", "\033[33;7m",
		"\033[34;7m", "\033[35;7m", "\033[36;7m"
	};
#endif

	if ((m = ch & ALLCOLOR) != term_attr) {
		putstr(cstr[m >> 8]);
		term_attr = ch & ALLCOLOR;
	}
	putchar(ch & NOCOLOR);
}
#else	/* COLOR */

#ifdef JAPAN		/* by Yasha (till "#else" of JAPAN) */
put_st_char(ch)
register short ch;
{
	static char wchrbuf[3] = "\0\0";
	static boolean kanji_flg = 0;

	if ((ch & ST_MASK) && (!term_stand_out)) {
		ch &= ~ST_MASK;
		putstr(SO);
		term_stand_out = 1;
	} else if ((!(ch & ST_MASK)) && term_stand_out) {
		putstr(SE);
		term_stand_out = 0;
	} else {
		ch &= ~ST_MASK;
	}

	if (kanji_flg) {
		wchrbuf[1] = (char) ch;
		putstr(wchrbuf);
		kanji_flg = 0;
#ifdef EUC
	} else if (ch & 0x80) {
#else	/* Shift JIS */
	} else if ((ch>=0x81 && ch<=0x9f) || (ch>=0xe0 && ch<=0xfc)) {
#endif
		wchrbuf[0] = (char) ch;
		kanji_flg = 1;
	} else
		putchar(ch);
}
#else	/* JAPAN */
void put_st_char(ch)
register ch;
{
	if ((ch & ST_MASK) && (!term_stand_out)) {
		ch &= ~ST_MASK;
		putstr(SO);
		putchar(ch);
		term_stand_out = 1;
	} else if ((!(ch & ST_MASK)) && term_stand_out) {
		putstr(SE);
		putchar(ch);
		term_stand_out = 0;
	} else {
		ch &= ~ST_MASK;
		putchar(ch);
	}
}
#endif	/* JAPAN */
#endif

#ifndef MSDOS
void get_term_info()
{
	FILE *fp;
	char *term, *tcf;
	char buf[BUFLEN];

/* rewritten by Yasha */
	if (tcf = md_getenv("TERMCAP")) {
		if (strlen(tcf) > 40
		    || (fp = fopen(tcf, "r")) == NULL) {
			tc_gtdata(tcf, (FILE *) NULL, buf);
			goto get_term_end;
		} else {
			fclose(fp);
			tc_file = tcf;
		}
	} else
		if (!(tc_file = tcf ? tcf :  md_gdtcf()))
			clean_up("I need a termcap file");

	if (!(term = md_getenv("TERM"))) {
		clean_up("Cannot find TERM variable in environ");
	}

	do {
	  TC = (char *) 0;
	  if ((fp = fopen(tc_file, "r")) == NULL) {
		sprintf(buf, "Cannot open TERMCAP file: %s", tc_file);
		clean_up(buf);
	  }
	  if (!tc_tname(fp, term, buf)) {
	    sprintf(buf, "Cannot find TERM type: %s in TERMCAP file: %s", term,
		    tc_file);
	    clean_up(buf);
	  }
	  tc_gtdata(NULL, fp, buf);	/* by Yasha */
	  fclose(fp);
	} while (term = TC);

    get_term_end:
	if ((!CM) || (!CL)) {
		clean_up("Terminal and termcap must have cm and cl");
	}
	tc_cmget();
/* end of patch */
}
#endif

#ifndef MSDOS
boolean tc_tname(fp, term, buf)
FILE *fp;
char *term;
char *buf;
{
	short i, j;
	boolean found = 0;
	char *fg;

	while (!found) {
		i = 0;
		fg = fgets(buf, BUFLEN, fp);
		if (fg != NULL) {
			if (	(buf[0] != '#') && (buf[0] != ' ') && (buf[0] != TAB) &&
					(buf[0] != CR) && (buf[0] != LF)) {
				while (buf[i] && (!found)) {
					j = 0;
					while (buf[i] == term[j]) {
						i++;
						j++;
					}
					if ((!term[j]) && ((buf[i] == '|') || (buf[i] == ':'))) {
						found = 1;
					} else {
						while (buf[i] && (buf[i] != '|') && (buf[i] != ':')) {
							i++;
						}
						if (buf[i]) {
							i++;
						}
					}
				}
			}
		} else {
			break;
		}
	}
	return(found);
}
#endif

/* Note (by Yasha)
	parameter 'tcf' is termcap string (if not NULL) */

#ifndef MSDOS
void tc_gtdata(tcf, fp, buf)	/* by Yasha */
char *tcf;		/* tcf: termcap (by Yasha) */
/*tc_gtdata(fp, buf)*/
FILE *fp;
char *buf;
{
	short i;
	boolean first = 1;

	if (tcf != NULL)	/* by Yasha */
		buf = tcf;	/* by Yasha */

	do {
		if (!first) {
			if ((buf[0] != TAB) && (buf[0] != ' ')) {
				break;
			}
		}
		first = 0;
		i = 0;
		while (buf[i]) {
			while (buf[i] && (buf[i] != ':')) {
				i++;
			}
			if (buf[i] == ':') {
				if (!strncmp(buf + i, ":cl=", 4)) {
					tc_gets(buf + i, &CL);
				} else if (!strncmp(buf + i, ":cm=", 4)) {
					tc_gets(buf + i, &CM);
				} else if (!strncmp(buf + i, ":up=", 4)) {
					tc_gets(buf + i, &UC);
				} else if (!strncmp(buf + i, ":do=", 4)) {
					tc_gets(buf + i, &DO);
				} else if (!strncmp(buf + i, ":vs=", 4)) {
					tc_gets(buf + i, &VS);
				} else if (!strncmp(buf + i, ":ve=", 4)) {
					tc_gets(buf + i, &VE);
				} else if (!strncmp(buf + i, ":ti=", 4)) {
					tc_gets(buf + i, &TI);
				} else if (!strncmp(buf + i, ":te=", 4)) {
					tc_gets(buf + i, &TE);
				} else if (!strncmp(buf + i, ":vs=", 4)) {
					tc_gets(buf + i, &VS);
				} else if (!strncmp(buf + i, ":ve=", 4)) {
					tc_gets(buf + i, &VE);
				} else if (!strncmp(buf + i, ":so=", 4)) {
					tc_gets(buf + i, &SO);
				} else if (!strncmp(buf + i, ":se=", 4)) {
					tc_gets(buf + i, &SE);
				} else if (!strncmp(buf + i, ":li#", 4)) {
					tc_gnum(buf + i, &LINES);
				} else if (!strncmp(buf + i, ":co#", 4)) {
					tc_gnum(buf + i, &COLS);
			/* by Yasha */
				} else if (!strncmp(buf + i, ":tc=", 4)) {
					tc_gets(buf + i, &TC);
				}
				i++;
			}
		}
	} while (tcf == NULL && fgets(buf, BUFLEN, fp) != NULL); /* by Yasha */
/*	} while (fgets(buf, BUFLEN, fp) != NULL);*/

/*	if ((!CM) || (!CL)) {
		clean_up("Terminal and termcap must have cm and cl");
	}
	tc_cmget();*/
}
#endif

#ifndef MSDOS
void tc_gets(ibuf, tcstr)
char *ibuf;
char **tcstr;
{
	short i, j, k, n;
	char obuf[BUFLEN];

	i = 4;
	j = 0;

	while (ibuf[i] && is_digit(ibuf[i])) {
		i++;
	}

	while (ibuf[i] && (ibuf[i] != ':')) {
		if (ibuf[i] == '\\') {
			i++;
			switch(ibuf[i]) {
			case 'E':
				obuf[j] = ESC;
				i++;
				break;
			case 'n':
				obuf[j] = LF;
				i++;
				break;
			case 'r':
				obuf[j] = CR;
				i++;
				break;
			case 'b':
				obuf[j] = BS;
				i++;
				break;
			case 't':
				obuf[j] = TAB;
				i++;
				break;
			case '0':
			case '1':
			case '2':
			case '3':
			case '4':
			case '5':
			case '6':
			case '7':
			case '8':
			case '9':
				n = 0;
				k = 0;
				while (k < 3 && ibuf[i] && is_digit(ibuf[i])) {
					n = (8 * n) + (ibuf[i] - '0');
					i++;
					k++;
				}
				obuf[j] = (char) n;
				break;
			default:
				obuf[j] = ibuf[i];
				i++;
			}
		} else if (ibuf[i] == '^') {
			obuf[j] = ibuf[i+1] - 64;
			i += 2;
		} else {
			obuf[j] = ibuf[i++];
		}
		j++;
	}
	obuf[j] = 0;
	if (!(*tcstr = md_malloc(j + 1))) {
		clean_up("cannot alloc() memory");
	}
	strcpy(*tcstr, obuf);
}
#endif

#ifndef MSDOS
void tc_gnum(ibuf, n)
char *ibuf;
int *n;
{
	short i;
	int r = 0;

	i = 4;

	while (is_digit(ibuf[i])) {
		r = (r * 10) + (ibuf[i] - '0');
		i++;
	}
	*n = r;
}
#endif

#ifndef MSDOS
void tstp()
{
	endwin();
	md_tstp();

	start_window();
	putstr(TI);
	putstr(VS);
	wrefresh(curscr);
	md_slurp();
}
#endif

#ifndef MSDOS
void tc_cmget()
{
	short i = 0, j = 0, rc_spec = 0;

	while (CM[i] && (CM[i] != '%') && (j < 15)) {
		cm_esc[j++] = CM[i++];
	}
	cm_esc[j] = 0;

	while (CM[i] && (rc_spec < 2)) {
		if (CM[i] == '%') {
			i++;
			switch(CM[i]) {
			case 'd':
				rc_spec++;
				break;
			case 'i':
				cm_inc = 1;
				break;
			case '2':
				cm_two = 1;
				rc_spec++;
				break;
			case '3':
				cm_three = 1;
				rc_spec++;
				break;
			case '.':
				cm_char = 1;
				rc_spec++;
				break;
			case 'r':
				cm_reverse = 1;
				break;
			case '+':
				i++;
				cm_inc = CM[i];
				cm_char = 1;
				rc_spec++;
				break;
			}
			i++;
		} else {
			j = 0;
			while (CM[i] && (CM[i] != '%')) {
				cm_sep[j++] = CM[i++];
			}
			cm_sep[j] = 0;
		}
	}

	j = 0;
	if (rc_spec == 2) {
		while (CM[i] && (j < 15)) {
			cm_end[j++] = CM[i++];
		}
	}
	cm_end[j] = 0;
}
#endif

#endif
