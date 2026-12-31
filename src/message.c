/*
 * message.c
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

#define	CTRL(c)	((c) & 037)

short msg_col = 0;
boolean msg_cleared = 1;
char hunger_str[8] = "";
#if defined(JAPAN) && !defined(CURSES)
static char hunger_buffer[5] = "";	/* by Yasha */
#endif

extern boolean cant_int, did_int, interrupted, save_is_interactive;
extern short add_strength;
extern short cur_level;

extern int reset;

/* windows: マップの画面に出すメッセージの履歴 */
#define LOG_SIZE 64		/* 覚えておく数 */
#define LOG_LINES 8		/* 1つのメッセージを折り返す行数の上限 */

static char msg_log[LOG_SIZE][MAX_PATH];	/* ファイル名も出すのでMAX_PATH */
static short log_next = 0;		/* 次に書く場所 */
static short log_count = 0;		/* 入っている数 */
static short log_new = 0;		/* そのうち、最後にキーを押してから出た数 */

/* マップの画面では履歴に加える。文章だけの画面では1行目に出し、前のメッセージが
 * 残っていればスペースを待つ。どちらの画面でも、msgが""なら確認のために待つ。
 */
void message(msg, intrpt)
char *msg;
boolean intrpt;
{
	if (!save_is_interactive || reset) {
		return;
	}
	if (intrpt) {
		interrupted = 1;
		md_slurp();
	}
	cant_int = 1;

	if (map_screen && msg[0]) {
		block_repeat();	/* 押しっぱなしで、気付かずに先へ進まないように */
		move(MIN_ROW-1, 0);
		clrtoeol();
		lstrcpyn(msg_log[log_next], msg, MAX_PATH);
		log_next = (log_next + 1) % LOG_SIZE;
		if (log_count < LOG_SIZE) log_count++;
		if (log_new < LOG_SIZE) log_new++;
		msg_col = 0;
	} else {
		if (!msg_cleared) {
			mvaddstr(MIN_ROW-1, msg_col, mesg[11]);
			refresh();
			wait_for_ack();
			check_message();
		}
		mvaddstr(MIN_ROW-1, 0, msg);
		addch(' ');
		msg_col = strlen(msg);
	}
	refresh();
	msg_cleared = 0;

	cant_int = 0;
	if (did_int) {
		did_int = 0;
		onintr();
	}
}

/* 入力を促す文章を出す。履歴には残らず、check_message()で消える */
void ask_message(char *msg, boolean intrpt)
{
	if (!save_is_interactive) {
		return;
	}
	if (intrpt) {
		interrupted = 1;
		md_slurp();
	}
	block_repeat();	/* コマンドのキーが、そのまま答えにならないように */
	check_message();
	mvaddstr(MIN_ROW-1, 0, msg);
	addch(' ');
	refresh();
	msg_cleared = 0;
	msg_col = strlen(msg);
}

/* 最後のメッセージを、もう一度新しいものとして目立たせる */
void remessage()
{
	if (log_count) {
		log_new = 1;
	}
}

/* キーが押されたので、今までのメッセージを古いものとして扱う */
void old_messages()
{
	log_new = 0;
}

void clear_messages()
{
	log_count = log_new = 0;
}

/* 文字列を、下端がbottomになるように折り返して描き、その上端を返す */
static int draw_lines(HDC hDC, char *s, int left, int top, int bottom, int cols, int y)
{
	int start[LOG_LINES+1];
	int i, w, n = 0;

	/* 全角文字の途中では折り返さない */
	start[0] = 0;
	for (i = 0; s[i]; i += w) {
		w = (IS_KANJI((unsigned char) s[i]) && s[i+1]) ? 2 : 1;
		if (i + w - start[n] > cols) {
			if (n == LOG_LINES - 1)
				break;
			start[++n] = i;
		}
	}
	start[n+1] = i;

	for (; n >= 0 && bottom - y >= top; n--) {
		bottom -= y;
		TextOut(hDC, left, bottom, s + start[n], start[n+1] - start[n]);
	}
	return bottom;
}

/* 履歴を、新しいものが下になるようにrcの中に描く。askは一番下に出す入力行。
 * x,yは半角文字の幅と高さ。
 */
void draw_messages(HDC hDC, RECT *rc, int x, int y, char *ask)
{
	int cols = (rc->right - rc->left) / x;
	int bottom = rc->bottom;
	int i;

	if (ask[0]) {
		SetTextColor(hDC, RGB(255,255,0));
		bottom = draw_lines(hDC, ask, rc->left, rc->top, bottom, cols, y);
	}
	for (i = 1; i <= log_count && bottom - y >= rc->top; i++) {
		SetTextColor(hDC, (i <= log_new) ? RGB(255,255,255) : RGB(144,144,144));
		bottom = draw_lines(hDC, msg_log[(log_next - i + LOG_SIZE) % LOG_SIZE],
				rc->left, rc->top, bottom, cols, y);
	}
}

void check_message()
{
	if (msg_cleared) {
		return;
	}
	move(MIN_ROW-1, 0);
	clrtoeol();
	refresh();
	msg_cleared = 1;
}

int get_direction()
{
	int dir;

	ask_message(mesg[55], 0);
	while (!is_direction(dir = rgetchar()))
		sound_bell();
	check_message();
	return dir;
}

int get_input_line(prompt, insert, buf, if_cancelled, add_blank, do_echo)
char *prompt, *buf, *insert, *if_cancelled;
boolean add_blank, do_echo;
{
	int n;

	n = do_input_line(1, 0, 0, prompt, insert,
			buf, if_cancelled, add_blank, do_echo, 0);
	return ((n < 0)? 0: n);
}

short input_line(row, col, insert, buf, ch)
int row, col, ch;
char *insert, *buf;
{
	return (do_input_line(0, row, col, "", insert, buf, "", 0, 1, ch));
}

short do_input_line(is_msg, row,col, prompt, insert, buf, if_cancelled, add_blank, do_echo, first_ch)
boolean is_msg;
int row, col;
char *prompt, *buf, *insert, *if_cancelled;
boolean add_blank, do_echo;
int first_ch;
{
	short ch;
	short i = 0, n = 0;
#ifdef JAPAN
	short k;
	char kanji[MAX_TITLE_LENGTH];
#endif
#if defined(JAPAN) && !defined(CURSES)
	char kdispbuf[3];		/* by Yasha */
#endif

	if (is_msg) {
		ask_message(prompt, 0);
		n = strlen(prompt) + 1;
	} else
		mvaddstr(row, col, prompt);

	if (insert[0]) {
		mvaddstr(row, col+n, insert);
		(void) strcpy(buf, insert);
		i = strlen(insert);
#ifdef JAPAN
		k = 0;
		while (k < i) {
			ch = (unsigned char) insert[k];
#ifdef EUC
			if (ch & 0x80) {	/* for EUC code by Yasha */
#else	/* Shift JIS */
			if (ch>=0x81 && ch<=0x9f || ch>=0xe0 && ch<=0xfc) {
#endif
				kanji[k] = kanji[k+1] = 1;
				k += 2;
			} else {
				kanji[k] = 0;
				k++;
			}
		}
#endif
		move(row, col+n+i);
		refresh();
	}

	text_input = 1;
#ifdef JAPAN
	for (;;) {
		if (first_ch) {
			ch = first_ch;
			first_ch = 0;
		} else
			ch = rgetchar();
		if (ch == '\r' || ch == '\n' || ch == CANCEL)
			break;
		if ((ch == '\b') && (i > 0)) {
			i -= kanji[i-1]? 2: 1;
			if (do_echo) {
				mvaddstr(row, col+n+i, "  ");
				move(row, col+n+i);
			}
#ifdef EUC
		} else if ((ch >= ' ' && !(ch & 0x80))	/* by Yasha */
#else	/* Shift JIS */
		} else if ((ch>=' ' && ch<='~' || ch >= 0xa0 && ch <= 0xde)
#endif
						&& (i < MAX_TITLE_LENGTH-2)) {
			if ((ch != ' ') || (i > 0)) {
				buf[i] = ch;
				kanji[i] = 0;
				if (do_echo)
					addch((unsigned char) ch);
				i++;
			}
#ifdef EUC
		} else if ((ch & 0x80)		/* for EUC code by Yasha */
#else	/* Shift JIS */
		} else if ((ch>=0x81 && ch<=0x9f || ch>=0xe0 && ch<=0xfc)
#endif
						&& (i < MAX_TITLE_LENGTH-3)) {
			buf[i] = ch;
			buf[i+1] = rgetchar();
			kanji[i] = kanji[i+1] = 1;
			if (do_echo) {
#if defined(JAPAN) && !defined(CURSES)
				kdispbuf[0] = buf[i];	/* by Yasha */
				kdispbuf[1] = buf[i+1];	/* by Yasha */
				kdispbuf[2] = '\0';	/* by Yasha */
				addstr(kdispbuf);	/* by Yahsa */
#else
				addch((unsigned char) buf[i]);
				addch((unsigned char) buf[i+1]);
#endif
			}
			i += 2;
		}
		refresh();
	}
	if (is_msg)
		check_message();
	while ((i > 0) && (buf[i-1] == ' ') && (kanji[i-1] == 0))
		i--;
	if (add_blank)
		buf[i++] = ' ';

#else /*JAPAN*/

	while (((ch = rgetchar()) != '\r') && (ch != '\n') && (ch != CANCEL)) {
		if ((ch >= ' ') && (ch <= '~') && (i < MAX_TITLE_LENGTH-2)) {
			if ((ch != ' ') || (i > 0)) {
				buf[i++] = ch;
				if (do_echo) {
					addch((unsigned char) ch);
				}
			}
		}
		if ((ch == '\b') && (i > 0)) {
			i--;
			if (do_echo) {
				mvaddch(row, col+n+i, ' ');
				move(row, col+n+i);
			}
		}
		refresh();
	}
	if (is_msg)
		check_message();
	if (add_blank) {
		buf[i++] = ' ';
	} else {
		while ((i > 0) && (buf[i-1] == ' ')) {
			i--;
		}
	}
#endif /*JAPAN*/
	text_input = 0;

	buf[i] = 0;

	if ((ch == CANCEL) || (i == 0) || ((i == 1) && add_blank)) {
		if (is_msg && if_cancelled) {
			message(if_cancelled, 0);
		}
		return ((ch == CANCEL)? -1: 0);
	}
	return (i);
}

short rgetchar()
{
	register short ch; /* shortに変更 */
#if defined(NeXT) && !defined(CURSES)	/* by Yasha (till "#endif") */
	int y, x;
#endif

	for(;;) {

		/* windows: セーブデータが開かれたら、読み込むところに戻るまでキーを待たない。
		 * 質問に答えるのを待っているループは、どれもCANCELで抜ける。
		 */
		if(!reset) MessageLoop();
		if(reset) return CANCEL;

/*		ch = getchar(); */
		ch = getcharWIN();
		charreset();

		switch(ch) {
		case '\022':
#if defined(NeXT) && !defined(CURSES)	/* by Yasha (till "#endif") */
			getyx(stdscr, y, x);
			move(0, 0);
			refresh();
#endif
			wrefresh(curscr);
#if defined(NeXT) && !defined(CURSES)	/* by Yasha (till "#endif") */
			move(y, x);
			refresh();
#endif
			break;
#ifdef UNIX_BSD4_2
		case '\032':
			/* putstr(CL); */
			fflush(stdout);
			tstp();
#if defined(NeXT) && !defined(CURSES)   /* by Yasha (till "#endif") */
                        getyx(stdscr, y, x);
                        move(0, 0);
                        refresh();
                        move(y, x);
                        refresh();
#endif
			break;
#endif
#ifndef ORIGINAL
		/*
		 * can't use X for save_screen purpose
		 * because 2nd byte of kanji might be an 'X'!
		 */
		case CTRL('D'):
#else
		case 'X':
#endif
			save_screen();
			break;
/*		default:
			return(ch); */
		}

		if(ch) return ch;
	}
}
/*
Level: 99 Gold: 999999 Hp: 999(999) Str: 99(99) Arm: 99 Exp: 21/10000000 Hungry
階: 99 金塊: 999999 体力: 999(999) 強さ: 99(99) 守備: 99 経験: 21/10000000 空腹
0    5    1    5    2    5    3    5    4    5    5    5    6    5    7    5
*/

void print_stats(stat_mask)
register char stat_mask;
{
	char buf[16];
	boolean label;
	int row = DROWS - 1;

	label = (stat_mask & STAT_LABEL) ? 1 : 0;

	if (stat_mask & STAT_LEVEL) {
		if (label) {
			mvaddstr(row, 0, mesg[56]);
		}
		/* max level taken care of in make_level() */
		sprintf(buf, "%d", cur_level);
#ifdef JAPAN
		mvaddstr(row, 4, buf);
#else
		mvaddstr(row, 7, buf);
#endif
		pad(buf, 2);
	}
	if (stat_mask & STAT_GOLD) {
		if (label) {
			if (rogue.gold > MAX_GOLD) {
				rogue.gold = MAX_GOLD;
			}
#ifdef JAPAN
			mvaddstr(row, 7, mesg[57]);
#else
			mvaddstr(row, 10, mesg[57]);
#endif
		}
		sprintf(buf, "%ld", rogue.gold);
#ifdef JAPAN
		mvaddstr(row, 13, buf);
#else
		mvaddstr(row, 16, buf);
#endif
		pad(buf, 6);
	}
	if (stat_mask & STAT_HP) {
		if (label) {
#ifdef JAPAN
			mvaddstr(row, 20, mesg[58]);
#else
			mvaddstr(row, 23, mesg[58]);
#endif
			if (rogue.hp_max > MAX_HP) {
				rogue.hp_current -= (rogue.hp_max - MAX_HP);
				rogue.hp_max = MAX_HP;
			}
		}
		sprintf(buf, "%d(%d)", rogue.hp_current, rogue.hp_max);
#ifdef JAPAN
		mvaddstr(row, 26, buf);
#else
		mvaddstr(row, 27, buf);
#endif
		pad(buf, 8);
	}
	if (stat_mask & STAT_STRENGTH) {
		if (label) {
#ifdef JAPAN
			mvaddstr(row, 35, mesg[59]);
#else
			mvaddstr(row, 36, mesg[59]);
#endif
		}
		if (rogue.str_max > MAX_STRENGTH) {
			rogue.str_current -= (rogue.str_max - MAX_STRENGTH);
			rogue.str_max = MAX_STRENGTH;
		}
		sprintf(buf, "%d(%d)", (rogue.str_current + add_strength),
			rogue.str_max);
		mvaddstr(row, 41, buf);
		pad(buf, 6);
	}
	if (stat_mask & STAT_ARMOR) {
		if (label) {
			mvaddstr(row, 48, mesg[60]);
		}
		if (rogue.armor && (rogue.armor->d_enchant > MAX_ARMOR)) {
			rogue.armor->d_enchant = MAX_ARMOR;
		}
		sprintf(buf, "%d", get_armor_class(rogue.armor));
#ifdef JAPAN
		mvaddstr(row, 54, buf);
#else
		mvaddstr(row, 53, buf);
#endif
		pad(buf, 2);
	}
	if (stat_mask & STAT_EXP) {
		if (label) {
#ifdef JAPAN
			mvaddstr(row, 57, mesg[61]);
#else
			mvaddstr(row, 56, mesg[61]);
#endif
		}
		/*  Max exp taken care of in add_exp() */
		sprintf(buf, "%d/%ld", rogue.exp, rogue.exp_points);
#ifdef JAPAN
		mvaddstr(row, 63, buf);
#else
		mvaddstr(row, 61, buf);
#endif
		pad(buf, 11);
	}
	if (stat_mask & STAT_HUNGER) {
		put_hunger();
	}
	refresh();
}

/* windows: 状態の行に、空腹は黄色、それより重い飢餓と瀕死は赤で書く。refresh()はしない。
 *
 * ヘルプから戻ったときやロードしたときは、状態の行が文字だけで書き戻されて
 * 色が消えるので、そのあとにも呼ぶ。
 */
void put_hunger()
{
	int row = DROWS - 1;

#ifdef COLOR
	color(strcmp(hunger_str, mesg[71]) ? RED : YELLOW);
#endif
#ifdef JAPAN
#ifdef CURSES
	{
/*#ifdef COLOR*/
#if defined(COLOR) || defined(JAPAN)	/* short when kanji by Yasha */
		extern short terminal[DROWS][DCOLS];
#else
		extern char terminal[DROWS][DCOLS];
#endif
		terminal[row][75] = '\0';	/* magic cookie (by Yasha) */
/*		terminal[row][75] = ' ';*/	/* magic cookie */
	}
#endif
	mvaddstr(row, 75, hunger_str);
#else
	mvaddstr(row, 73, hunger_str);
#endif
#ifdef COLOR
	color(WHITE);
#endif
	clrtoeol();
#if defined(JAPAN) && !defined(CURSES)
	strncpy(hunger_buffer, hunger_str, 4);	/* by Yasha */
#endif
}

#if defined(JAPAN) && !defined(CURSES)
char *get_status_line()			/* added func. by Yasha */
{
	static char bf[DCOLS];
	int i;

	strcpy(bf, mesg[62]);
	sprintf(bf+ 4, "%d",  cur_level);
	sprintf(bf+13, "%ld", rogue.gold);
	sprintf(bf+26, "%d(%d)", rogue.hp_current, rogue.hp_max);
	sprintf(bf+41, "%d(%d)", (rogue.str_current + add_strength),
		rogue.str_max);
	sprintf(bf+54, "%d", get_armor_class(rogue.armor));
	sprintf(bf+63, "%d/%ld", rogue.exp, rogue.exp_points);
	strncpy(bf+75, hunger_buffer, 4);

	for (i = 74 ; i >= 0; --i)
		if (bf[i] == '\0')
			bf[i] = ' ';

	return bf;
}
#endif

void pad(s, n)
char *s;
short n;
{
	short i;

	for (i = strlen(s); i < n; i++) {
		addch(' ');
	}
}

void save_screen()
{
	FILE *fp;
	short i, j;
	char buf[DCOLS+2];
	boolean found_non_blank;

#ifdef UNIX
	if ((fp = fopen("rogue.screen", "w")) != NULL) {
#endif
#ifdef MSDOS
	if ((fp = fopen("rogue.scr", "w")) != NULL) {
#endif
		for (i = 0; i < DROWS; i++) {
			found_non_blank = 0;
			for (j = (DCOLS - 1); j >= 0; j--) {
				buf[j] = mvinch(i, j);
				if (!found_non_blank) {
					if ((buf[j] != ' ') || (j == 0)) {
						buf[j + ((j == 0) ? 0 : 1)] = 0;
						found_non_blank = 1;
					}
				}
			}
			fputs(buf, fp);
			putc('\n', fp);
		}
		fclose(fp);
	} else {
		sound_bell();
	}
}

void sound_bell()
{
	putchar(7);
	fflush(stdout);
	MessageBeep(0xffffffff); /* windows */
}

boolean is_digit(ch)
short ch;
{
	return(boolean)((ch >= '0') && (ch <= '9'));
}

int r_index(str, ch, last)
char *str;
int ch;
boolean last;
{
	int i;

	if (last) {
		for (i = strlen(str) - 1; i >= 0; i--) {
			if (str[i] == ch) {
				return(i);
			}
		}
	} else {
		for (i = 0; str[i]; i++) {
			if (str[i] == ch) {
				return(i);
			}
		}
	}
	return(-1);
}
