/*
 * invent.c
 *
 * This source herein may be modified and/or distributed by anybody who
 * so desires, with the following restrictions:
 *    1.)  No portion of this notice shall be removed.
 *    2.)  Credit shall not be taken for the creation of this source.
 *    3.)  This code is not to be traded, sold, or used for personal
 *         gain or profit.
 *
 */

#include "rogue.h"

#define swap_string(x,y) {t = x; x = y; y = t;}

boolean is_wood[WANDS];

char *wand_materials[WAND_MATERIALS] = {
	mesg[410], mesg[411], mesg[412], mesg[413], mesg[414], mesg[415],
	mesg[416], mesg[417], mesg[418], mesg[419], mesg[420], mesg[421],
	mesg[422], mesg[423], mesg[424], mesg[425], mesg[426], mesg[427],
	mesg[428], mesg[429], mesg[430], mesg[431], mesg[432], mesg[433],
	mesg[434], mesg[435], mesg[436], mesg[437], mesg[438], mesg[439]
};

char *gems[GEMS] = {
	mesg[440], mesg[441], mesg[442], mesg[443], mesg[444], mesg[445],
	mesg[446], mesg[447], mesg[448], mesg[449], mesg[450], mesg[451],
	mesg[452], mesg[453]
};

char *syllables[MAXSYLLABLES] = {
	mesg[454], mesg[455], mesg[456], mesg[457], mesg[458], mesg[459],
	mesg[460], mesg[461], mesg[462], mesg[463], mesg[464], mesg[465],
	mesg[466], mesg[467], mesg[468], mesg[469], mesg[470], mesg[471],
	mesg[472], mesg[473], mesg[474], mesg[475], mesg[476], mesg[477],
	mesg[478], mesg[479], mesg[480], mesg[481], mesg[482], mesg[483],
	mesg[484], mesg[485], mesg[486], mesg[487], mesg[488], mesg[489],
	mesg[490], mesg[491], mesg[492], mesg[493]
};

extern boolean wizard;
extern HWND hWnd;	/* windows */

char descs[DROWS][DCOLS];	/* multi-purpose screen saver */

/* windows: 未鑑定の物か。識別すると、get_desc()の名前が詳しくなる物をいう。
 * 呼び名を付けただけの物も、まだ正体はわからないので未鑑定とする。
 */
static boolean is_unidentified(object *obj)
{
	struct id *id_table = get_id_table(obj);
	boolean known;	/* 種類がわかっているか */

	if (wizard || !id_table)	/* 食料や魔除けには、わからないことがない */
		return 0;

	known = (id_table[obj->which_kind].id_status == IDENTIFIED);
	switch (obj->what_is) {
	case SCROL:
	case POTION:
		return !known;
	case RING:
		/* 強さのある指輪のほかは、種類がわかればそれ以上のことはない */
		if (known && obj->which_kind != DEXTERITY && obj->which_kind != ADD_STRENGTH)
			return 0;
		break;
	}
	return !obj->identified;	/* 武器と鎧の強さ、杖の残り回数、指輪の強さ */
}

/* windows: 持ち物の一覧に出す文字の色。未鑑定の物はYELLOW、そのうち
 * 呼び名を付けた物はCYAN、ほかはWHITE
 */
static short name_color(object *obj)
{
	if (!is_unidentified(obj))
		return WHITE;
	return (get_id_table(obj)[obj->which_kind].id_status == CALLED) ? CYAN : YELLOW;
}

void inventory(pack, mask)
object *pack;
unsigned short mask;
{
	object *obj;
	short i, j, maxlen, n;
	short row, col;
	char *p;
	short colors[DROWS];	/* windows: 行の文字の色 */
#ifdef JAPAN
	char *msg = "  ＝スペースを押してください＝";
	short len = 30;
#else
	char *msg = " --Press space to continue--";
	short len = 28;
#endif

	if (!(obj = pack->next_object)) {
		message(mesg[26], 0);
		return;
	}

#define	Protected(obj)	((obj->what_is & ARMOR) && obj->is_protected)
nextpage:
	i = 0;
	maxlen = len;
	while (obj && i < DROWS - 2) {
		if (obj->what_is & mask) {
			p = descs[i];
			*p++ = ' ';
			*p++ = obj->ichar;
			*p++ = Protected(obj)? '}': ')';
			*p++ = ' ';
			get_desc(obj, p, 0);
			if ((n = strlen(descs[i])) > maxlen)
				maxlen = n;
			colors[i] = name_color(obj);
			i++;
		}
		obj = obj->next_object;
	}
	colors[i] = WHITE;
	(void) strcpy(descs[i++], msg);

	if (i == 0)
		return;

	col = DCOLS - (maxlen + 2);
	popup_text(1);
	for (row = 0; row < i; row++) {
		if (row > 0) {
			for (j = col; j < DCOLS; j++) {
				descs[row-1][j-col] = mvinch(row, j);
			}
			descs[row-1][j-col] = 0;
		}
#ifdef COLOR
		color(colors[row]);
#endif
		mvaddstr(row, col, descs[row]);
#ifdef COLOR
		color(WHITE);
#endif
		clrtoeol();
	}
	popup_text(0);
	refresh();
	wait_for_ack();

	move(0, 0);
	clrtoeol();
#ifdef COLOR
	for (j = 1; j < i; j++) {
		move(j, col);
		for (p = descs[j-1]; *p; p++)
			addch(colored(*p));
	}
#else
#if defined(CURSES) || !defined(JAPAN)	/* if.. by Yasha */
	for (j = 1; j < i; j++)
		mvaddstr(j, col, descs[j-1]);
#else
	for (j = 1; j < i; j++) {	/* by Yasha */
		move(j, col);		/* by Yasha */
		clrtoeol();		/* by Yasha */
		addstr(descs[j-1]);	/* by Yasha */
	}				/* by Yasha */
	move(DROWS - 1, 0);	/* by Yasha */
	clrtoeol();		/* by Yasha */
	print_stats(STAT_ALL);	/* by Yasha */
#endif
#endif

#ifdef CURSES	/* if.. by Yasha */
#ifdef JAPAN
	for (j = 0; j < i; j++)
		touch(j, col, DCOLS-1);
#endif
#endif
	if (obj)
		goto nextpage;
}

/* windows: 画面の右下にいつも出しておく持ち物。足元に物があれば、最後に足す
 *
 * 描き直しはいつ起こるかわからず、セーブデータを読んでいる途中などは
 * rogue.packをたどれないので、1手ごとに作った一覧の方を描く。
 */
#define PACK_LINES 32	/* 持ち物の記号はa～zなので、足元の物を足しても足りる */
#define FLOOR_KEY ','	/* 足元の物の記号。拾うコマンドと同じ */

static struct {
	char key;		/* 持ち物の記号かFLOOR_KEY */
	char icon;		/* 絵にする文字 */
	boolean used;	/* 装備しているか */
	short color;	/* 文字の色。name_color()の値 */
	char text[DCOLS+8];
	RECT rc;		/* 画面に描いた場所 */
} pack_line[PACK_LINES];
static int pack_lines = 0;
static int pack_page = 0;	/* 画面に出すページ。最初のページが0 */
static int pack_first = 0;	/* そのページの最初の行 */
static int pack_shown = 0;	/* そのページに描いた行数 */

void update_pack()
{
	object *obj;
	char *p;

	pack_lines = 0;
	for (obj = rogue.pack.next_object; obj && pack_lines < PACK_LINES-1; obj = obj->next_object) {
		pack_line[pack_lines].key = (char) obj->ichar;
		pack_line[pack_lines].icon = get_mask_char(obj->what_is);
		pack_line[pack_lines].used = (obj->in_use_flags & BEING_USED) ? 1 : 0;
		pack_line[pack_lines].color = name_color(obj);
		p = pack_line[pack_lines].text;
		*p++ = (char) obj->ichar;
		*p++ = Protected(obj)? '}': ')';
		*p++ = ' ';
		get_desc(obj, p, 0);
		pack_lines++;
	}

	if ((dungeon[rogue.row][rogue.col] & OBJECT) &&
		(obj = object_at(&level_objects, rogue.row, rogue.col))) {
		pack_line[pack_lines].key = FLOOR_KEY;
		pack_line[pack_lines].icon = get_mask_char(obj->what_is);
		pack_line[pack_lines].used = 0;
		pack_line[pack_lines].color = name_color(obj);
		p = pack_line[pack_lines].text;
		strcpy(p, "足元：");
		get_desc(obj, p + strlen(p), 0);
		pack_lines++;
	}
}

/* 持ち物の、次のページを出す。最後のページの次は最初に戻る */
void next_pack_page()
{
	pack_page++;	/* ページの数は描くときに決まるので、draw_pack()で戻す */
	block_repeat();	/* 押しっぱなしで、何度も切り替わらないように */
}

/* 持ち物をrcの中に描く。x,yは半角文字の幅と高さ。
 *
 * 入りきらないときはページに分け、出していないページの物は右端に絵だけを並べる。
 */
void draw_pack(HDC hDC, RECT *rc, int x, int y)
{
	RECT r;
	int i, page, pages, right;
	int w = tile_size + x;	/* 絵だけの列の幅 */
	int h = max(y, tile_size);
	int rows = (rc->bottom - rc->top) / h;

	pack_shown = 0;
	if (rows < 1)
		return;

	pages = (pack_lines + rows - 1) / rows;
	if (pack_page >= pages)
		pack_page = 0;
	pack_first = rows * pack_page;
	pack_shown = min(pack_lines - pack_first, rows);
	right = rc->right - ((pages > 1)? w * (pages - 1): 0);

	for (i = 0; i < pack_lines; i++) {
		page = i / rows;
		r.top = rc->top + h * (i % rows);
		r.bottom = r.top + h;
		if (page != pack_page) {
			draw_tile(hDC, right + w * ((page < pack_page)? page: page - 1) + x,
				r.top + (h - tile_size) / 2, pack_line[i].icon);
			continue;
		}
		r.left = rc->left;
		r.right = right;	/* はみ出す名前は途中で切る */
		pack_line[i].rc = r;

		draw_tile(hDC, r.left, r.top + (h - tile_size) / 2, pack_line[i].icon);
		/* 未鑑定の物の色は、状態の行の空腹などと同じ表から取る。ほかは、装備している物を明るくする */
		if (pack_line[i].color != WHITE)
			SetTextColor(hDC, attr_fg[pack_line[i].color]);
		else
			SetTextColor(hDC, pack_line[i].used ? RGB(255,255,255) : RGB(176,176,176));
		ExtTextOut(hDC, r.left + tile_size + x, r.top + (h - y) / 2, ETO_CLIPPED,
			&r, pack_line[i].text, strlen(pack_line[i].text), NULL);
	}
}

/* 画面の(x,y)にある持ち物の記号(足元の物はFLOOR_KEY)。なければ0。
 * コマンドを待っている間だけ調べる
 */
short pack_at(int x, int y)
{
	POINT pt;
	int i;

	if (!command_wait || !map_screen)
		return 0;

	pt.x = x;
	pt.y = y;
	for (i = pack_first; i < pack_first + pack_shown && i < pack_lines; i++) {
		if (PtInRect(&pack_line[i].rc, pt))
			return pack_line[i].key;
	}
	return 0;
}

/* 持ち物のメニューに出すコマンド。この順に並べる */
static const struct {
	char cmd;
	unsigned short mask;	/* 使える持ち物の種類 */
	short used;		/* 0:装備していないときだけ 1:装備しているときだけ -1:いつでも */
	const char *label;
	char hand;		/* 指輪をはめる手('l'か'r')。ほかは0 */
} pack_command[] = {
	{ 'q', POTION,	-1, "飲む\tq" },
	{ 'r', SCROL,	-1, "読む\tr" },
	{ 'e', FOOD,	-1, "食べる\te" },
	{ 'z', WAND,	-1, "振りかざす\tz" },
	{ 'w', WEAPON,	 0, "手に持つ\tw" },
	{ 'W', ARMOR,	 0, "着る\tW" },
	{ 'T', ARMOR,	 1, "脱ぐ\tT" },
	{ 'P', RING,	 0, "左手にはめる\tP", 'l' },
	{ 'P', RING,	 0, "右手にはめる\tP", 'r' },
	{ 'R', RING,	 1, "はずす\tR" },
	{ 't', ALL_OBJECTS,	-1, "投げる\tt" },	/* キーと同じく、武器でなくても投げられる */
	{ 'c', SCROL | POTION | WAND | RING,	-1, "呼び名を付ける\tc" },
	{ 'd', ALL_OBJECTS,	-1, "落とす\td" }
};

/* 記号がletterの持ち物の名前を、メニューの一番上に出す。どれをクリックしたのか
 * わかるようにするためのもので、選ぶことはできない。
 *
 * 普通の行にすると、選べなくてもマウスを重ねたときに色が変わってしまう。
 * 色が変わらない区切り線として足し、名前はdraw_menu_title()で描く。
 */
static void add_menu_title(HMENU menu, short letter)
{
	int i;

	for (i = 0; i < pack_lines && pack_line[i].key != letter; i++)
		;
	if (i == pack_lines)
		return;

	AppendMenu(menu, MF_OWNERDRAW | MF_SEPARATOR, 0, pack_line[i].text);
	AppendMenu(menu, MF_SEPARATOR, 0, NULL);
}

/* メニューの文字と同じフォントを作る。使い終わったらDeleteObject()で消す */
static HFONT create_menu_font()
{
	NONCLIENTMETRICS ncm;

	ncm.cbSize = sizeof(ncm);
	if (!SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0))
		return NULL;
	return CreateFontIndirect(&ncm.lfMenuFont);
}

/* メニューの名前の行を描き、その大きさをsizeに入れる。rcがNULLなら大きさを調べるだけ */
static void put_menu_title(HDC hDC, const char *text, RECT *rc, SIZE *size)
{
	WCHAR wide[sizeof(pack_line[0].text)];
	HFONT font = create_menu_font();
	HGDIOBJ old = font ? SelectObject(hDC, font) : NULL;
	int len;

	/* メニューのフォントはSJIS用とは限らないので、Unicodeにして描く */
	len = MultiByteToWideChar(932, 0, text, -1, wide, sizeof(wide) / sizeof(wide[0])) - 1;
	if (len < 0)
		len = 0;

	GetTextExtentPoint32W(hDC, wide, len, size);
	if (rc) {
		SetBkMode(hDC, TRANSPARENT);
		SetTextColor(hDC, GetSysColor(COLOR_MENUTEXT));
		/* ほかの行は左にチェックの印の幅が空いているので、それに揃える */
		TextOutW(hDC, rc->left + GetSystemMetrics(SM_CXMENUCHECK),
			rc->top + (rc->bottom - rc->top - size->cy) / 2, wide, len);
	}

	if (font) {
		SelectObject(hDC, old);
		DeleteObject(font);
	}
}

/* WM_MEASUREITEM: メニューの名前の行の大きさを答える */
void measure_menu_title(MEASUREITEMSTRUCT *mis)
{
	HDC hDC = GetDC(NULL);
	SIZE size = { 0, 0 };

	put_menu_title(hDC, (const char *) mis->itemData, NULL, &size);
	ReleaseDC(NULL, hDC);
	mis->itemWidth = size.cx + GetSystemMetrics(SM_CXMENUCHECK);
	mis->itemHeight = size.cy + 6;
}

/* WM_DRAWITEM: メニューの名前の行を描く */
void draw_menu_title(DRAWITEMSTRUCT *dis)
{
	SIZE size = { 0, 0 };

	if (dis->itemAction & ODA_DRAWENTIRE)
		put_menu_title(dis->hDC, (const char *) dis->itemData, &dis->rcItem, &size);
}

/* 記号がletterの持ち物に使えるコマンドを、マウスの位置にメニューで出す。
 * 選ばれたコマンドの文字を返し、そのコマンドの対象をletterにする。選ばれなければ0。
 * letterがFLOOR_KEYなら足元の物で、拾うことだけができる。
 */
short pack_menu(short letter)
{
	object *obj = get_letter_object(letter);
	HMENU menu;
	POINT pt;
	int i, used, full, sel;

	if ((!obj && letter != FLOOR_KEY) || !(menu = CreatePopupMenu()))
		return 0;

	add_menu_title(menu, letter);
	if (letter == FLOOR_KEY) {
		AppendMenu(menu, MF_STRING, FLOOR_KEY, "拾う\t,");
	} else {
		used = (obj->in_use_flags & BEING_USED) ? 1 : 0;
		for (i = 0; i < sizeof(pack_command) / sizeof(pack_command[0]); i++) {
			if (!(obj->what_is & pack_command[i].mask) || pack_command[i].used == !used)
				continue;
			/* もう指輪をしている手は、選べないようにする */
			full = (pack_command[i].hand == 'l' && rogue.left_ring) ||
				(pack_command[i].hand == 'r' && rogue.right_ring);
			AppendMenu(menu, MF_STRING | (full ? MF_GRAYED : 0), i + 1, pack_command[i].label);
		}
	}

	GetCursorPos(&pt);
	/* 名前の行を描くメッセージがhWndに届くように、TPM_NONOTIFYは付けない */
	sel = TrackPopupMenu(menu, TPM_RETURNCMD, pt.x, pt.y, 0, hWnd, NULL);
	DestroyMenu(menu);

	if (!sel || letter == FLOOR_KEY)	/* 拾うコマンドは、対象を尋ねない */
		return (short) sel;

	picked_letter = letter;
	picked_hand = pack_command[sel-1].hand;
	return pack_command[sel-1].cmd;
}

void mix_colors()
{
	short i, j;
	char *t;
	extern char *po_color[];

	for (i = 0; i < POTIONS; i++) {
		strcpy(id_potions[i].title, po_color[i]);	/* by Yahsa */
/*		id_potions[i].title = po_color[i];*/
	}
	for (i = 0; i < POTIONS; i++) {
		j = get_rand(i, POTIONS - 1);
		swap_string(id_potions[i].title, id_potions[j].title);
	}
}

void make_scroll_titles()
{
	short i, j, n, len;
	short sylls, s;

	for (i = 0; i < SCROLS; i++) {
		sylls = get_rand(2, 5);
#ifdef JAPAN
		(void) strcpy(id_scrolls[i].title, "「");
		len = 2;
		for (j = 0; j < sylls; j++) {
			s = get_rand(1, (MAXSYLLABLES-1));
			n = strlen(syllables[s]);
			if (len + n - 1 >= MAX_TITLE_LENGTH - 2)
				break;
			(void) strcat(id_scrolls[i].title, syllables[s]);
			len += n;
		}
		(void) strcpy(id_scrolls[i].title+(len-1), "」");
#else
		(void) strcpy(id_scrolls[i].title, "'");
		for (j = 0; j < sylls; j++) {
			s = get_rand(1, (MAXSYLLABLES-1));
			(void) strcat(id_scrolls[i].title, syllables[s]);
		}
		n = strlen(id_scrolls[i].title);
		(void) strcpy(id_scrolls[i].title+(n-1), "' ");
#endif
	}
}

#ifdef JAPAN /* for whole function */
void get_desc(obj, desc, capitalized)
register object *obj;
register char *desc;
boolean capitalized;
{
	char *item_name, *p;
	struct id *id_table;
	char more_info[32];
	short i;

	*desc = 0;
	if (obj->what_is == AMULET) {
		(void) strcpy(desc, mesg[27]);
		return;
	}
	item_name = name_of(obj);
	if (obj->what_is == GOLD) {
		znum(desc, obj->quantity, 0);
		strcat(desc, mesg[28]);
		return;
	}
	if (obj->what_is == WEAPON && obj->quantity > 1) {
		znum(desc, obj->quantity, 0);
		strcat(desc, mesg[29]);
	} else if (obj->what_is == FOOD) {
		znum(desc, obj->quantity, 0);
		strcat(desc, (obj->which_kind == RATION)? mesg[30]: mesg[31]);
		(void) strcat(desc, item_name);
		goto ANA;
	} else if (obj->what_is != ARMOR && obj->quantity > 1) {
		znum(desc, obj->quantity, 0);
		strcat(desc, mesg[32]);
	}
	id_table = get_id_table(obj);

	if (wizard) {
		goto ID;
	}
	if (obj->what_is & (WEAPON | ARMOR | WAND | RING)) {
		goto CHECK;
	}

	switch(id_table[obj->which_kind].id_status) {
	case UNIDENTIFIED:
CHECK:
		switch(obj->what_is) {
		case SCROL:
			(void) strcat(desc, id_table[obj->which_kind].title);
			(void) strcat(desc, mesg[33]);
			(void) strcat(desc, item_name);
			break;
		case POTION:
			(void) strcat(desc, id_table[obj->which_kind].title);
			(void) strcat(desc, item_name);
			break;
		case WAND:
		case RING:
			if (obj->identified ||
			(id_table[obj->which_kind].id_status == IDENTIFIED)) {
				goto ID;
			}
			if (id_table[obj->which_kind].id_status == CALLED) {
				goto CALL;
			}
			(void) strcat(desc, id_table[obj->which_kind].title);
			(void) strcat(desc, item_name);
			break;
		case ARMOR:
			if (obj->identified) {
				goto ID;
			}
			(void) strcpy(desc, id_table[obj->which_kind].title);
			break;
		case WEAPON:
			if (obj->identified) {
				goto ID;
			}
			(void) strcat(desc, name_of(obj));
			break;
		}
		break;
	case CALLED:
CALL:	switch(obj->what_is) {
		case SCROL:
		case POTION:
		case WAND:
		case RING:
			p = id_table[obj->which_kind].title;
#ifdef EUC
			if (*desc && *p >= ' ' && !(0x80 & *p))	/* by Yasha */
#else	/* Shift JIS */
			if (*desc && (*p >= ' ' && *p <= '~' ||
						*p >= '\240' && *p < '\340'))
#endif
				(void) strcat(desc, " ");
			(void) strcat(desc, p);
			(void) strcat(desc, mesg[34]);
			(void) strcat(desc, item_name);
			break;
		}
		break;
	case IDENTIFIED:
ID:		switch(obj->what_is) {
		case SCROL:
		case POTION:
			(void) strcat(desc, id_table[obj->which_kind].real);
			(void) strcat(desc, item_name);
			break;
		case RING:
			(void) strcat(desc, id_table[obj->which_kind].real);
			if (wizard || obj->identified) {
				if ((obj->which_kind == DEXTERITY) ||
					(obj->which_kind == ADD_STRENGTH)) {
					strcpy(more_info, "（");
					znum(more_info, obj->class, 1);
					strcat(more_info, "）");
					(void) strcat(desc, more_info);
				}
			}
			(void) strcat(desc, item_name);
			break;
		case WAND:
			(void) strcat(desc, id_table[obj->which_kind].real);
			(void) strcat(desc, item_name);
			if (wizard || obj->identified) {
				strcpy(more_info, "［");
				znum(more_info, obj->class, 0);
				strcat(more_info, "］");
				(void) strcat(desc, more_info);
			}
			break;
		case ARMOR:
			strcpy(desc, "（");
			znum(desc, obj->d_enchant, 1);
			strcat(desc, "）");
			(void) strcat(desc, id_table[obj->which_kind].title);
			strcpy(more_info, "［");
			znum(more_info, get_armor_class(obj), 0);
			strcat(more_info, "］");
			(void) strcat(desc, more_info);
			break;
		case WEAPON:
			strcat(desc, "（");
			znum(desc, obj->hit_enchant, 1);
			strcat(desc, "，");
			znum(desc, obj->d_enchant, 1);
			strcat(desc, "）");
			(void) strcat(desc, name_of(obj));
			break;
		}
		break;
	}
ANA:
	i = obj->in_use_flags;
	if (i & BEING_WIELDED) {
		p = mesg[35];
	} else if (i & BEING_WORN) {
		p = mesg[36];
	} else if (i & ON_LEFT_HAND) {
		p = mesg[37];
	} else if (i & ON_RIGHT_HAND) {
		p = mesg[38];
	} else {
		p = "";
	}
	(void) strcat(desc, p);
}

#else /*JAPAN for whole function get_desc */

void get_desc(obj, desc, capitalized)
object *obj;
char *desc;
boolean capitalized;
{
	char *p;
	char *item_name;
	struct id *id_table;
	char more_info[32];
	short i;

	if (obj->what_is == AMULET) {
		(void) strcpy(desc, mesg[27]);
		if (!capitalized)
			*desc = 't';
		return;
	}
	item_name = name_of(obj);

	if (obj->what_is == GOLD) {
		sprintf(desc, mesg[28], obj->quantity);
		return;
	}

	if (obj->what_is != ARMOR) {
		if (obj->quantity == 1) {
			strcpy(desc, capitalized? "A ": "a ");
		} else {
			sprintf(desc, "%d ", obj->quantity);
		}
	}
	if (obj->what_is == FOOD) {
		if (obj->which_kind == RATION) {
			if (obj->quantity > 1) {
				sprintf(desc, mesg[30], obj->quantity);
			} else {
				strcpy(desc, capitalized? "Some ": "some ");
			}
		} else {
			strcpy(desc, capitalized? "A ": "a ");
		}
		(void) strcat(desc, item_name);
		goto ANA;
	}
	id_table = get_id_table(obj);

	if (wizard) {
		goto ID;
	}
	if (obj->what_is & (WEAPON | ARMOR | WAND | RING)) {
		goto CHECK;
	}

	switch(id_table[obj->which_kind].id_status) {
	case UNIDENTIFIED:
CHECK:
		switch(obj->what_is) {
		case SCROL:
			(void) strcat(desc, item_name);
			(void) strcat(desc, mesg[33]);
			(void) strcat(desc, id_table[obj->which_kind].title);
			break;
		case POTION:
			(void) strcat(desc, id_table[obj->which_kind].title);
			(void) strcat(desc, item_name);
			break;
		case WAND:
		case RING:
			if (obj->identified ||
			(id_table[obj->which_kind].id_status == IDENTIFIED)) {
				goto ID;
			}
			if (id_table[obj->which_kind].id_status == CALLED) {
				goto CALL;
			}
			(void) strcat(desc, id_table[obj->which_kind].title);
			(void) strcat(desc, item_name);
			break;
		case ARMOR:
			if (obj->identified) {
				goto ID;
			}
			(void) strcpy(desc, id_table[obj->which_kind].title);
			break;
		case WEAPON:
			if (obj->identified) {
				goto ID;
			}
			(void) strcat(desc, name_of(obj));
			break;
		}
		break;
	case CALLED:
CALL:	switch(obj->what_is) {
		case SCROL:
		case POTION:
		case WAND:
		case RING:
			(void) strcat(desc, item_name);
			(void) strcat(desc, mesg[34]);
			(void) strcat(desc, id_table[obj->which_kind].title);
			break;
		}
		break;
	case IDENTIFIED:
ID:		switch(obj->what_is) {
		case SCROL:
		case POTION:
			(void) strcat(desc, item_name);
			(void) strcat(desc, id_table[obj->which_kind].real);
			break;
		case RING:
			if (wizard || obj->identified) {
				if ((obj->which_kind == DEXTERITY) ||
					(obj->which_kind == ADD_STRENGTH)) {
					sprintf(more_info, "%s%d ",
						((obj->class > 0) ? "+" : ""),
						obj->class);
					(void) strcat(desc, more_info);
				}
			}
			(void) strcat(desc, item_name);
			(void) strcat(desc, id_table[obj->which_kind].real);
			break;
		case WAND:
			(void) strcat(desc, item_name);
			(void) strcat(desc, id_table[obj->which_kind].real);
			if (wizard || obj->identified) {
				sprintf(more_info, "[%d]", obj->class);
				(void) strcat(desc, more_info);
			}
			break;
		case ARMOR:
			sprintf(desc, "%s%d ",
				((obj->d_enchant >= 0) ? "+" : ""),
				obj->d_enchant);
			(void) strcat(desc, id_table[obj->which_kind].title);
			sprintf(more_info, "[%d] ", get_armor_class(obj));
			(void) strcat(desc, more_info);
			break;
		case WEAPON:
			sprintf(desc+strlen(desc), "%s%d, %s%d ",
				((obj->hit_enchant >= 0) ? "+" : ""),
				obj->hit_enchant,
				((obj->d_enchant >= 0) ? "+" : ""),
				obj->d_enchant);
			(void) strcat(desc, name_of(obj));
			break;
		}
		break;
	}
ANA:
	if (!strncmp(desc, (capitalized? "A ": "a "), 2)) {
		if (is_vowel(desc[2])) {
			for (i = strlen(desc) + 1; i > 1; i--) {
				desc[i] = desc[i-1];
			}
			desc[1] = 'n';
		}
	}
	i = obj->in_use_flags;
	if (i & BEING_WIELDED) {
		p = mesg[35];
	} else if (i & BEING_WORN) {
		p = mesg[36];
	} else if (i & ON_LEFT_HAND) {
		p = mesg[37];
	} else if (i & ON_RIGHT_HAND) {
		p = "(on right hand)";
	} else {
		p = "";
	}
	(void) strcat(desc, p);
}
#endif /*JAPAN for whole function get_desc() */

void get_wand_and_ring_materials()
{
	short i, j;
	char *p;
	boolean used[WAND_MATERIALS];

	for (i = 0; i < WAND_MATERIALS; i++) {
		used[i] = 0;
	}
	for (i = 0; i < WANDS; i++) {
		do {
			j = get_rand(0, WAND_MATERIALS-1);
		} while (used[j]);
		used[j] = 1;
		p = id_wands[i].title;
		(void) strcpy(p, wand_materials[j]);
#ifdef JAPAN
		(void) strcat(p, mesg[39]);
#endif
		is_wood[i] = (j > MAX_METAL);
	}
	for (i = 0; i < GEMS; i++) {
		used[i] = 0;
	}
	for (i = 0; i < RINGS; i++) {
		do {
			j = get_rand(0, GEMS-1);
		} while (used[j]);
		used[j] = 1;
		p = id_rings[i].title;
		(void) strcpy(p, gems[j]);
#ifdef JAPAN
		(void) strcat(p, mesg[40]);
#endif
	}
}

void single_inv(ichar)
short ichar;
{
	short ch;
	char *p;
	object *obj;
	char desc[DCOLS];

	ch = ichar? ichar: pack_letter(mesg[41], ALL_OBJECTS);

	if (ch == CANCEL) {
		return;
	}
	if (!(obj = get_letter_object(ch))) {
		message(mesg[41], 0);
		return;
	}
	p = desc;
	*p++ = ch;
	*p++ = ((obj->what_is & ARMOR) && obj->is_protected) ? '}' : ')';
	*p++ = ' ';
	get_desc(obj, p, 1);
	message(desc, 0);
}

struct id *get_id_table(obj)
object *obj;
{
	switch(obj->what_is) {
	case SCROL:
		return(id_scrolls);
	case POTION:
		return(id_potions);
	case WAND:
		return(id_wands);
	case RING:
		return(id_rings);
	case WEAPON:
		return(id_weapons);
	case ARMOR:
		return(id_armors);
	}
	return((struct id *) 0);
}

void inv_armor_weapon(is_weapon)
boolean is_weapon;
{
	if (is_weapon) {
		if (rogue.weapon) {
			single_inv(rogue.weapon->ichar);
		} else {
			message(mesg[43], 0);
		}
	} else {
		if (rogue.armor) {
			single_inv(rogue.armor->ichar);
		} else {
			message(mesg[44], 0);
		}
	}
}

#ifndef ORIGINAL
struct	dlist {
	short	type, no;
	char	*name, *real;
#ifdef JAPAN
	char	*sub;
#endif
}	dlist[SCROLS + POTIONS + WANDS + RINGS + 4];

struct	dobj {
	short	type;
	char	ch, max;
	char	*name;
	struct	id *id;
}	dobj[] = {
		{ SCROL,  '?', SCROLS,  mesg[3], id_scrolls },
		{ POTION, '!', POTIONS, mesg[4], id_potions },
		{ WAND,   '/', WANDS,   mesg[5], id_wands   },
		{ RING,   '=', RINGS,   mesg[8], id_rings   },
		{ 0 }
};

void discovered()
{
	short i, j, n;
	short ch, maxlen, found;
	short row, col;
	struct dlist *dp, *enddp;
	struct dobj *op;
	char *p;
#ifdef JAPAN
	char *msg = "  ＝スペースを押してください＝";
	short len = 30;
#else
	char *msg = " --Press space to continue--";
	short len = 28;
#endif

	ask_message(mesg[45], 0);
	while (r_index("?!/=*\033", (ch = rgetchar()), 0) == -1)
		sound_bell();
	check_message();
	if (ch == '\033')
		return;

	found = 0;
	dp = dlist;
	for (op = dobj; op->type; op++) {
		if (ch != op->ch && ch != '*')
			continue;
		for (i = 0; i < op->max; i++) {
			j = op->id[i].id_status;
			if (j == IDENTIFIED || j == CALLED) {
				dp->type = op->type;
				dp->no = i;
				dp->name = op->name;
				if (wizard || j == IDENTIFIED) {
					dp->real = op->id[i].real;
#ifdef JAPAN
					dp->sub  = "";
#endif
				} else {
					dp->real = op->id[i].title;
#ifdef JAPAN
					dp->sub  = mesg[34];
#endif
				}
#ifndef JAPAN
				if (op->type == WAND && is_wood[i])
					dp->name = "staff ";
#endif
				found |= op->type;
				dp++;
			}
		}
		if ((found & op->type) == 0) {
			dp->type = op->type;
			dp->no = -1;
			dp->name = op->name;
			dp++;
		}
		dp->type = 0;
		dp++;
	}
	enddp = dp;

	if (found == 0) {
		message(mesg[46], 0);
		return;
	}

	dp = dlist;

nextpage:
	i = 0;
	maxlen = len;
	while (dp < enddp && i < DROWS-2) {
		p = descs[i];
		if (dp->type == 0) {
			(void) strcpy(p, "");
		} else if (dp->no < 0) {
			(void) sprintf(p, mesg[47], dp->name);
#ifndef JAPAN
			descs[i][strlen(p)-1] = 's';
#endif
#ifdef JAPAN
		} else {
			(void) strcpy(p, "  ");
			(void) strcat(p, dp->real);
			(void) strcat(p, dp->sub);
			(void) strcat(p, dp->name);
#else
		} else {
			p[0] = ' ';
			(void) strcpy(p+1, dp->name);
			(void) strcat(p, dp->real);
			p[1] -= 'a' - 'A';
#endif
		}
		if ((n = strlen(p)) > maxlen)
			maxlen = n;
		i++;
		dp++;
	}

	if (i == 0 || i == 1 && !descs[0][0]) {
		/*
		 * can be here only in 2nd pass (exactly one page)
		 */
		return;
	}

	strcpy(descs[i++], msg);
	col = DCOLS - (maxlen + 2);
	popup_text(1);
	for (row = 0; row < i; row++) {
		if (row > 0) {
			for (j = col; j < DCOLS; j++)
				descs[row-1][j-col] = mvinch(row, j);
			descs[row-1][j-col] = 0;
		}
		mvaddstr(row, col, descs[row]);
		clrtoeol();
	}
	popup_text(0);
	refresh();
	wait_for_ack();

	move(0, 0);
	clrtoeol();
#ifdef COLOR
	for (j = 1; j < i; j++) {
		move(j, col);
		for (p = descs[j-1]; *p; p++)
			addch(colored(*p));
	}
#else
#if defined(CURSES) || !defined(JAPAN)	/* if.. by Yasha */
	for (j = 1; j < i; j++)
		mvaddstr(j, col, descs[j-1]);
#else
	for (j = 1; j < i; j++) {	/* by Yasha */
		move(j, col);		/* by Yasha */
		clrtoeol();		/* by Yasha */
		addstr(descs[j-1]);	/* by Yasha */
	}				/* by Yasha */
	move(DROWS - 1, 0);	/* by Yasha */
	clrtoeol();		/* by Yasha */
	print_stats(STAT_ALL);	/* by Yasha */
#endif
#endif

#ifdef CURSES	/* if.. by Yasha */
#ifdef JAPAN
	for (j = 0; j < i; j++)
		touch(j, col, DCOLS-1);
#endif
#endif
	if (dp < enddp)
		goto nextpage;
}
#endif /*ORIGINAL*/

#ifdef JAPAN
static char *_num[10] = { "０","１","２","３","４","５","６","７","８","９" };

void znum(buf, n, plus)
char *buf;
int n, plus;
{
	char s[10], *p;

	while (*buf)
		buf++;
	if (plus && n >= 0) {
		strcpy(buf, "＋");
		buf += 2;
	}
	sprintf(s, "%d", n);
	for (p = s; *p; p++) {
		strcpy(buf, (*p == '-')? "－": _num[*p - '0']);
		buf += 2;
	}
}

void lznum(buf, n, plus)
char *buf;
long n;
int plus;
{
	char s[13], *p;

	while (*buf)
		buf++;
	if (plus && n >= 0L) {
		strcpy(buf, "＋");
		buf += 2;
	}
	sprintf(s, "%ld", n);
	for (p = s; *p; p++) {
		strcpy(buf, (*p == '-')? "－": _num[*p - '0']);
		buf += 2;
	}
}
#endif
