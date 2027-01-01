/*
 * play.c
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
#include <stdlib.h>
#include "rogue.h"

#define	CTRL(c)	((c) & 037)

boolean interrupted = 0;
char *unknown_command = mesg[115];

extern short party_room, bear_trap;
extern char hit_message[];
extern boolean wizard, trap_door;

extern int reset;
extern short map_buffer[DROWS][DCOLS];

boolean command_wait = 0;	/* コマンドの入力を待っている間は1 */

void play_level()
{
	short ch, cmd, oldcmd;
	int count;

	cmd = '.';
	for (;;) {

		if(reset) return; /* windows */

		interrupted = 0;
		if (hit_message[0]) {
			message(hit_message, 1);
			hit_message[0] = 0;
		}
		if (trap_door) {
			trap_door = 0;
			return;
		}
		update_pack();
		move(rogue.row, rogue.col);
		refresh();

		oldcmd = cmd;
		picked_letter = picked_hand = 0;
		command_wait = 1;
		ch = cmd = rgetchar();
		command_wait = 0;
		old_messages();
		check_message();
		count = 0;
CH:
		switch(ch) {
		case '.':
			rest((count > 0) ? count : 1);
			break;
		case 's':
			search(((count > 0) ? count : 1), 0);
			break;
		case 'i':
			inventory(&rogue.pack, ALL_OBJECTS);
			break;
		case 'f':
			fight(0);
			break;
		case 'F':
			fight(1);
			break;
		case 'h':
		case 'j':
		case 'k':
		case 'l':
		case 'y':
		case 'u':
		case 'n':
		case 'b':
			(void) one_move_rogue(ch, 1);
			break;
		case 'H':
		case 'J':
		case 'K':
		case 'L':
		case 'B':
		case 'Y':
		case 'U':
		case 'N':
		case CTRL('H'):
		case CTRL('J'):
		case CTRL('K'):
		case CTRL('L'):
		case CTRL('Y'):
		case CTRL('U'):
		case CTRL('N'):
		case CTRL('B'):
			multiple_move_rogue(ch);
			break;
		case 'e':
			eat();
			break;
		case 'q':
			quaff();
			break;
		case 'r':
			read_scroll();
			break;
		case 'm':
			move_onto();
			break;
		case 'd':
			drop();
			break;
		case 'P':
			put_on_ring();
			break;
		case 'R':
			remove_ring();
			break;
		case CTRL('P'):
			remessage();
			break;
		case CTRL('W'):
			wizardize();
			break;
		case '>':
			if (drop_check()) {
				play_sound(SOUND_STAIRS);
				return;
			}
			break;
		case '<':
			if (check_up()) {
				play_sound(SOUND_STAIRS);
				return;
			}
			break;
		case ')':
		case ']':
			inv_armor_weapon(ch == ')');
			break;
		case '=':
			inv_rings();
			break;
		case '^':
			id_trap();
			break;
		case 'I':
			single_inv(0);
			break;
		case 'T':
			take_off();
			break;
		case 'W':
			wear();
			break;
		case 'w':
			wield();
			break;
		case 'c':
			call_it();
			break;
		case 'z':
			zapp();
			break;
		case 't':
			throw();
			break;
		case 'A':
			throw_again();
			break;
		case 'v':
message("Rogue-clone: Version II. (Tim Stoehr was here), tektronix!zeus!tims ", 0);
#ifndef ORIGINAL
message("Japanese edition: Ver.1.3a (enhanced by ohta@src.ricoh.co.jp)", 0);
message("Ver.1.3aS program bug fix/separate (by brx@kmc.kyoto-u.ac.jp)", 0);	/* by Yasha */
message("for Win32 Ver.1.3.x  (by 風桜へぽぽ - hepopo@sp.office.ne.jp)", 0);	/* by へぽぽ */
message(APP_NAME "  (by yatricia)", 0);	/* 画像版 */
message(mesg[1], 0);		/* for message version */
#endif
			break;
		case 'Q':
			quit(0);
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
			move(rogue.row, rogue.col);
			refresh();
			do {
				if (count < 100) {
					count = (10 * count) + (ch - '0');
				}
				command_wait = 1;	/* 回数のあとは、またコマンドを待つ */
				ch = rgetchar();
				command_wait = 0;
			} while (is_digit(ch));
			if (ch != CANCEL) {
				goto CH;
			}
			break;
		case ' ':
			break;
		case CTRL('I'):
			if (wizard) {
				inventory(&level_objects, ALL_OBJECTS);
			} else {
				message(unknown_command, 0);
			}
			break;
		case CTRL('S'):
			if (wizard) {
				draw_magic_map();
			} else {
				message(unknown_command, 0);
			}
			break;
		case CTRL('T'):
			if (wizard) {
				show_traps();
			} else {
				message(unknown_command, 0);
			}
			break;
		case CTRL('O'):
			if (wizard) {
				show_objects();
			} else {
				message(unknown_command, 0);
			}
			break;
		case CTRL('A'):
			show_average_hp();
			break;
#ifndef ORIGINAL
		case CTRL('G'):
#endif
		case CTRL('C'):
			if (wizard) {
				new_object_for_wizard();
			} else {
				message(unknown_command, 0);
			}
			break;
		case CTRL('M'):
			if (wizard) {
				show_monsters();
			} else {
				message(unknown_command, 0);
			}
			break;
		case 'S':
			save_game();
			break;
		case ',':
			kick_into_pack();
			break;
#ifndef ORIGINAL
		case CTRL('X'):
			if (!wizard) {
				message(unknown_command, 0);
				break;
			}
			draw_magic_map();
			show_monsters();
			show_objects();
			show_traps();
			break;
		case '?':
			help();
			break;
		case '@':
			print_stats(STAT_ALL);
			break;
		case 'D':
			discovered();
			break;
		case '/':
			identify();
			break;
		case 'o':
			options();
			break;
		case '!':
			doshell();
			break;
		case 'a':
			ch = cmd = oldcmd;
			goto CH;
#endif /* ORIGINAL */
		default:
			message(unknown_command, 0);
			break;
		}
	}
}

#ifndef ORIGINAL
char *help_message[] = {
mesg[116], mesg[117], mesg[118], mesg[119], mesg[120], mesg[121],
mesg[122], mesg[123], mesg[124], mesg[125], mesg[126], mesg[127],
mesg[128], mesg[129], mesg[130], mesg[131], mesg[132], mesg[133],
mesg[134], mesg[135], mesg[136], mesg[137],
"A\t\t最後に投げた物を、同じ方角へもう一度投げる",	/* 画像版。mesg.msgは元の版のままにする */
#ifdef JAPAN
"＝スペースを押してください＝",
#else
"--Press space to continue--",
#endif
(char *) 0
};

void help()
{
	register int row, col;
	int n;

	for (row = 0; row < DROWS; row++)
		for (col = 0; col < DCOLS; col++)
			descs[row][col] = mvinch(row, col);
	clear();
	for (n = 0; help_message[n]; n++) {
		mvaddstr(n, 0, help_message[n]);
		clrtoeol();
	}
	refresh();
	wait_for_ack();

#if !defined(CURSES) && defined(JAPAN)	/* if.. by Yasha (for NeXT jcurses) */
	for (row = 0; row < DROWS - 1; row++) {	/* by Yasha */
#else
	for (row = 0; row < DROWS; row++) {
#ifdef JAPAN
		touch(row, 0, DCOLS-1);
#endif
#endif
		move(row, 0);
#if !defined(CURSES) && defined(JAPAN)
		clrtoeol();	/* by Yasha */
#endif
		for (col = 0; col < DCOLS; col++) {
			if (row == DROWS - 1 && col == DCOLS - 1)
				continue;
			if (row < MIN_ROW || row >= DROWS - 1)
				addch((unsigned char) descs[row][col]);
			else
				addch(colored(descs[row][col]));
		}
	}
#if !defined(CURSES) && defined(JAPAN)
	move(DROWS - 1, 0);	/* by Yasha */
	clrtoeol();		/* by Yasha */
	print_stats(STAT_ALL);	/* by Yasha */
#endif
	put_hunger();
	refresh();
}

extern char *m_names[];
static char *o_names[] = {
	mesg[138], mesg[139], mesg[140], mesg[141], mesg[142], mesg[143],
	mesg[144], mesg[145], mesg[146], mesg[147], mesg[148], mesg[149],
	mesg[150], mesg[151], mesg[152], mesg[153], mesg[154]
};

#define IS_MONSTER_CHAR(ch) ((ch) >= 'A' && (ch) <= 'Z')

/* 画面の文字が表すものの名前。何も表さない文字なら0 */
static char *char_name(int ch)
{
	int n;

	if (IS_MONSTER_CHAR(ch))
		return m_names[ch - 'A'];
	n = r_index("@.|-+#%^*:])?!/=,", ch, 0);
	return (n < 0)? (char *) 0: o_names[n];
}

void identify()
{
	short ch;
	char *p, buf[80];

	ask_message(mesg[155], 0);

again:
	ch = rgetchar();
	if (ch == '\033') {
		check_message();
		return;
	}
	if (ch >= 'a' && ch <= 'z')
		ch += 'A' - 'a';
	if (!(p = char_name(ch))) {
		sound_bell();
		goto again;
	}
	check_message();
	sprintf(buf, "'%c': %s", ch, p);
	message(buf, 0);
}

/* windows: マップに出ているモンスターと道具の一覧を、rcの中に2列で描く。
 * x,yは半角文字の幅と高さ。
 *
 * マップに出ている絵だけを元にするので、道具に化けたモンスターや、幻覚で
 * 違って見えているものの正体は出ない。モンスターを先に、それぞれ近い順に
 * 並べ、入りきらない分は出さない。
 */
void draw_seen(HDC hDC, RECT *rc, int x, int y)
{
	RECT r;
	char buf[80+8];		/* 名前と個数 */
	int count[128], dist[128];
	int i, j, ch, d, best;
	int w = (rc->right - rc->left) / 2;
	int h = max(y, tile_size);
	int rows = (rc->bottom - rc->top) / h;

	ZeroMemory(count, sizeof(count));
	for (i = MIN_ROW; i < DROWS - 1; i++) {
		for (j = 0; j < DCOLS; j++) {
			ch = map_buffer[i][j] & 0x7f;
			if (!IS_MONSTER_CHAR(ch) && (!ch || r_index("*:])?!/=,", ch, 0) < 0))
				continue;
			d = max(abs(i - rogue.row), abs(j - rogue.col));
			if (!IS_MONSTER_CHAR(ch))
				d += DCOLS;	/* 道具はどのモンスターよりも後 */
			if (!count[ch] || d < dist[ch])
				dist[ch] = d;
			count[ch]++;
		}
	}

	for (i = 0; i < rows * 2; i++) {
		best = 0;
		for (ch = 1; ch < 128; ch++)
			if (count[ch] && (!best || dist[ch] < dist[best]))
				best = ch;
		if (!best)
			break;

		r.left = rc->left + w * (i / rows);
		r.right = r.left + w - x;
		r.top = rc->top + h * (i % rows);
		r.bottom = r.top + h;

		if (count[best] > 1)
			sprintf(buf, "%s x%d", char_name(best), count[best]);
		else
			strcpy(buf, char_name(best));

		draw_tile(hDC, r.left, r.top + (h - tile_size) / 2, best);
		SetTextColor(hDC, IS_MONSTER_CHAR(best) ? RGB(255,255,255) : RGB(176,176,176));
		ExtTextOut(hDC, r.left + tile_size + x, r.top + (h - y) / 2, ETO_CLIPPED,
			&r, buf, strlen(buf), NULL);

		count[best] = 0;
	}
}

void options()
{
	register int row, col;
	int n, i, j, changed;
	short ch;
	short pos[DROWS];
	boolean bbuf[DROWS];
	char cbuf[DROWS][MAX_TITLE_LENGTH];
	char optbuf[BUFSIZ];

	for (row = 0; row < DROWS; row++)
		for (col = 0; col < DCOLS; col++)
			descs[row][col] = mvinch(row, col);
	clear();
	for (n = 0; envopt[n].name; n++) {
		mvaddstr(n, 0, optdesc[n]);
		addstr(" (\"");
		addstr(envopt[n].name);
		addstr("\"): ");
		if (envopt[n].bp) {
			bbuf[n] = *(envopt[n].bp);
			addstr(bbuf[n]? "Yes": "No");
		} else {
			strcpy(cbuf[n], *(envopt[n].cp));
			if (envopt[n].ab) {
				i = strlen(cbuf[n]);
				cbuf[n][i-1] = 0;
			}
			addstr(cbuf[n]);
		}
		pos[n] = strlen(optdesc[n]) + strlen(envopt[n].name) + 7;
	}

	i = 0;
	while (i >= 0 && i < n) {
		if (envopt[i].bp)
			move(i, pos[i]);
		else
			move(i, pos[i]+strlen(cbuf[i]));
		refresh();
		ch = rgetchar();
		if (ch == CANCEL)
			break;
		if (r_index("-\r\n", ch, 0) > -1) {
			if (envopt[i].bp) {
				addstr(bbuf[i]? "Yes": "No");
				clrtoeol();
			}
			if (ch == '-')
				i--;
			else
				i++;
			continue;
		}
		if (envopt[i].bp) {
			if (ch >= 'A' && ch <= 'Z')
				ch += 'a'- 'Z';
			if (ch != 'y' && ch != 'n') {
				mvaddstr(i, pos[i], "(Yes or No)");
				continue;
			}
			addstr((ch == 'y')? "Yes": "No");
			clrtoeol();
			bbuf[i] = (ch == 'y');
			i++;
		} else {
			j = input_line(i, pos[i], cbuf[i], optbuf, ch);
			if (j < 0)
				break;
			strcpy(cbuf[i], optbuf);
			i++;
		}
	}
	changed = (i < 0 || i >= n);
	if (changed) {
		move(n+1, 0);
#ifdef JAPAN
		addstr("＝スペースを押してください＝");
#else
		addstr("--Press space to continue--");
#endif
		refresh();
		wait_for_ack();
	}
#if defined(CURSES) || !defined(JAPAN)	/* #if.. by Yasha */
#ifdef JAPAN
	for (row = 0; row < n; row++)
		touch(row, 0, DCOLS-1);
#endif
	for (row = 0; row < DROWS; row++) {
#else
	for (row = 0; row < DROWS - 1; row++) {	/* by Yasha */
#endif
		move(row, 0);
#if !defined(CURSES) && defined(JAPAN)
		clrtoeol();			/* by Yasha */
#endif
		for (col = 0; col < DCOLS; col++) {
			if (row == DROWS - 1 && col == DCOLS - 1)
				continue;
			if (row < MIN_ROW || row >= DROWS - 1)
				addch((unsigned char) descs[row][col]);
			else
				addch(colored(descs[row][col]));
		}
	}
#if !defined(CURSES) && defined(JAPAN)
	move(DROWS - 1, 0);	/* by Yasha */
	clrtoeol();		/* by Yasha */
	print_stats(STAT_ALL);	/* by Yasha */
#endif

	if (changed) {
		optbuf[0] = 0;
		for (i = 0; i < n; i++) {
			strcat(optbuf, ",");
			if (envopt[i].bp) {
				if (!bbuf[i])
					strcat(optbuf, "no");
				strcat(optbuf, envopt[i].name);
			} else {
				strcat(optbuf, envopt[i].name);
				strcat(optbuf, ":");
				strcat(optbuf, cbuf[i]);
			}
		}
		set_opts(optbuf);
	}
	put_hunger();
	refresh();
}

#ifdef MSDOS
#ifndef LC4
#include <process.h>
#endif
#endif

void doshell()
{
	char *cmd, *md_getenv();

#if defined(MSDOS) && !defined(HUMAN)		/* by Yasha */
/*#ifdef MSDOS*/
	if ((cmd = md_getenv("COMSPEC")) == NULL) {
#ifdef JAPAN
		message("環境変数 COMSPEC がセットされていません", 0);
#else
		message("Sorry, no COMSPEC...", 0);
#endif
		return;
	}
#endif /*MSDOS*/
#ifdef UNIX
	if ((cmd = md_getenv("SHELL")) == NULL)
		cmd = "/bin/sh";
#endif /*UNIX*/
	move(DROWS-1, 0);
	refresh();
	stop_window();
	if (*org_dir)
		md_chdir(org_dir);
#ifdef MSDOS
	putstr("\r\n\r\n");
	putstr(mesg[156]);
	putstr("\r\n");
#ifdef HUMAN			/* by Yasha */
	system("");		/* by Yasha */
/*#ifdef LC4*/
#elif defined(LC4)		/* by Yasha */
	forkl(cmd, cmd, NULL);
#else
	spawnl(P_WAIT, cmd, cmd, NULL);
#endif
#endif /*MSDOS*/
#ifdef UNIX
	md_ignore_signals();
#if defined(JAPAN) && !defined(CURSES)
	raw();				/* by Yasha */
#endif
	putstr(mesg[157]);
	putstr("\r\n");
	system(cmd);
	md_heed_signals();
#endif /*UNIX*/
	if (game_dir && *game_dir)
		md_chdir(game_dir);
	start_window();
	wrefresh(curscr);
}

#endif /* ORIGINAL */
