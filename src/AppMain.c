#include "rogue.h"
#include "resource.h"

/**************************************************************************
	変数定義
**************************************************************************/

extern short party_room;
#ifndef ORIGINAL
extern char *nick_name;
char mesg[507][80];	/* for separation */
#endif

extern short buffer[DROWS][DCOLS];
extern short map_buffer[DROWS][DCOLS];

extern char *rest_file;
extern boolean do_restore;

extern char login_name[30];

extern char hit_message[];
extern char *new_level_message;
extern boolean trap_door;

/* windows */
HWND hWnd;
HINSTANCE hInst;
const char strClassName[]="ROGUE_CLONE_II_WIN"; // ウィンドウクラス名
const char strAppName[]=APP_NAME; // アプリケーション名

char strini[MAX_PATH];
char strmesg[MAX_PATH];
char strdefname[30];

char strfile[MAX_PATH];
short ch = 0;
int reset = 0;

LOGFONT lf;
int iPoint;

/* 作業フォルダを、実行ファイルのあるフォルダにする。
 * 別のフォルダから起動されても、tiles.bmp、mesg.msg、rogue.sco を同じ場所で扱うため。
 */
static void enter_exe_dir()
{
	char path[MAX_PATH],*p,*end = 0;

	if(!GetModuleFileName(NULL,path,MAX_PATH)) return;

	/* 「表」などの2バイト目も'\\'と同じ値なので、CharNext()で1文字ずつ進む */
	for(p=path;*p;p=CharNext(p))
		if(*p == '\\') end = p;
	if(!end) return;

	end[1] = 0;	/* C:\ の直下でも正しいように、'\\'は残す */
	SetCurrentDirectory(path);
}

/**************************************************************************
	WinMain
**************************************************************************/

int WINAPI WinMain(HINSTANCE hInstance,HINSTANCE hPrevInstance,LPSTR lpCmdLine,int nCmdShow)
{
	WNDCLASSEX wcx;
/*	HDC hDC;
	HFONT hFont,hFontOld;
*/

#ifndef ORIGINAL
	int first = 1;
	char buf[80];
#endif

	int ret = 0;
	char str[MAX_PATH+64];

	hInst=hInstance;

	/* Font 作成 */
/*	hDC=GetDC(hWnd);
	hFont=CreateFont(16,8,0,0,0,0,0,0,SHIFTJIS_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,FIXED_PITCH,"ＭＳ明朝");
	hFontOld=(HFONT)SelectObject(hDC,hFont);
*/
	/* 二重起動防止 */
	if(FindWindow(strClassName,0)){ MessageBox(0,"もうすでに起動しています！",strAppName,0); return 0;}

	/* ウィンドウクラスの登録 */
	wcx.cbSize			= sizeof(WNDCLASSEX);
	wcx.style			= 0;/*CS_DBLCLKS;*/
	wcx.lpfnWndProc		= WinProc;
	wcx.cbClsExtra		= 0;
	wcx.cbWndExtra		= 0;
	wcx.hInstance		= hInst;
	wcx.hIcon			= (HICON)LoadImage(hInst,MAKEINTRESOURCE(IDI_ICON),IMAGE_ICON,32,32,LR_DEFAULTCOLOR);
	wcx.hIconSm			= (HICON)LoadImage(hInst,MAKEINTRESOURCE(IDI_ICON),IMAGE_ICON,16,16,LR_DEFAULTCOLOR);
	wcx.hCursor			= (HCURSOR)LoadCursor(NULL,IDC_ARROW);
	wcx.hbrBackground	= (HBRUSH)GetStockObject(BLACK_BRUSH); // 太字対応
	wcx.lpszMenuName	= MAKEINTRESOURCE(IDR_MENU);
	wcx.lpszClassName	= strClassName;
	if(!RegisterClassEx(&wcx)){ MessageBox(NULL,"ウィンドウクラスの登録に失敗しました！",0,0); return 0;} // クラス登録

	/* ウィンドウ作成 */
	hWnd=CreateWindowEx(WS_EX_ACCEPTFILES,strClassName,strAppName,WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX|WS_CAPTION,0,0,0,0,HWND_DESKTOP,NULL,hInst,0);
	if(!hWnd){ MessageBox(NULL,"ウィンドウの作成に失敗しました！",0,0); return 0;}

	enter_exe_dir();

	/* タイル画像の読み込み(loadINIでウィンドウの大きさを決める前に行う) */
	load_tiles();

	/* INI読み込み */
	GetModuleFileName(NULL,strini,MAX_PATH);
	strini[strlen(strini)-3]=0; strcat(strini,"INI");
	loadINI();
	ShowWindow(hWnd,nCmdShow);

	/* Rogue 初期化 */
	memset(buffer,0x20,DROWS*DCOLS*sizeof(short));

	/* mesg file */
/*	strcpy(strmesg,"mesg");*/
	if((ret = read_mesg(strmesg)) != 0)
	{
		if(ret < 0)
		{
			sprintf(str,"%s が開けません！",strmesg);
			MessageBox(hWnd,str,0,0);
		}
		else if(ret > 0)
		{
			sprintf(str,"%s の %d 番目にエラーがあります！",strmesg,ret);
			MessageBox(hWnd,str,0,0);
		}

		MessageBox(hWnd,"代わりに mesg.msg を開きます",strAppName,0);
		if((ret = read_mesg("mesg.msg")) != 0)
		{
			MessageBox(hWnd,"またエラーです。終了します。",0,0);
			return 1;
		}
	}

	/* s: score r: restore */
/*	if (init(argc - 1, argv + 1))*/
	if(init(0,""))
	{	/* restored game */
		goto PL;
	}

LOAD:

	if(reset) /* load file / replay */
	{
		/* 前のゲームの画面や、次に処理するはずだったことを残さない */
		clear();
		clear_messages();
		clear_ground();
		clear_ending();
		clear_last_throw();
		hit_message[0] = 0;
		trap_door = 0;
		new_level_message = 0;
		turns = 0;
		if(reset == RESET_LOAD)
		{
			restore(rest_file);
			reset = 0;
			goto PL;
		}
		new_game();
		reset = 0;
		first = 1;
	}

	for (;;)
	{
		clear_level();
		make_level();
		put_objects();
		put_stairs();
		add_traps();
		put_mons();
		put_player(party_room);
		print_stats(STAT_ALL);
#ifndef ORIGINAL
		if (first)
		{
			sprintf(buf,mesg[10],nick_name);
			message(buf, 0);
		}
	PL:
		first = 0;
#else
	PL:
#endif
		play_level(); /* 無限ループ */
		free_stuff(&level_objects);
		free_stuff(&level_monsters);

		if(reset) goto LOAD; /* windows */
	}

	return 0; /* msg.wParam; */
}

/* do_input_line()で文字を入力している間は1 */
boolean text_input = 0;

/* 持ち物のページを切り替えるキー(Tabとテンキーの*)か。質問の答えを待っている間も使える。
 * 文字キー側の*は、質問で一覧を出すのに使うので含めない。
 */
static boolean page_key(WPARAM key)
{
	return (key == VK_TAB || key == VK_MULTIPLY) && !text_input && map_screen;
}

/* 移動のキーがShiftと一緒に押されたか。lpはWM_KEYDOWNのlParam。
 *
 * NumLockがオンのときにShiftとテンキーを押すと、WindowsはShiftを離したことにして、
 * 矢印やHomeなどとして届ける。本物の矢印やHomeとは、KF_EXTENDEDがないことで見分ける。
 */
static boolean shift_pressed(WPARAM key, LPARAM lp)
{
	if(GetKeyState(VK_SHIFT) < 0) return 1;

	return (GetKeyState(VK_NUMLOCK) & 1) && !(HIWORD(lp) & KF_EXTENDED) &&
		!(key >= VK_NUMPAD0 && key <= VK_NUMPAD9);
}

/* 矢印キーとテンキーを、移動(5は休む)や階段、探すコマンドに直す。それ以外のキーなら0。
 * Shiftと一緒ならHなど、CtrlならCtrl+Hなどの、続けて進むコマンドにする。
 * 文字の入力中や、オプションなど文章だけの画面では、普通のキーとして扱う。
 * lpはWM_KEYDOWNのlParam。
 */
static short move_key(WPARAM key, LPARAM lp)
{
	short dir;

	if(text_input || !map_screen) return 0;

	/* 移動は方角の答えにもなるが、これらはコマンドを待っている間だけ。
	 * 持ち物を選ぶ質問で、0がsの持ち物にならないようにする
	 */
	if(command_wait) switch(key)
	{
	case VK_NUMPAD0: case VK_INSERT:	return 's';
	case VK_ADD:		return '>';
	case VK_SUBTRACT:	return '<';
	}

	switch(key)
	{
	case VK_NUMPAD7: case VK_HOME:	dir = 'y'; break;
	case VK_NUMPAD8: case VK_UP:	dir = 'k'; break;
	case VK_NUMPAD9: case VK_PRIOR:	dir = 'u'; break;
	case VK_NUMPAD4: case VK_LEFT:	dir = 'h'; break;
	case VK_NUMPAD5: case VK_CLEAR:	return '.';
	case VK_NUMPAD6: case VK_RIGHT:	dir = 'l'; break;
	case VK_NUMPAD1: case VK_END:	dir = 'b'; break;
	case VK_NUMPAD2: case VK_DOWN:	dir = 'j'; break;
	case VK_NUMPAD3: case VK_NEXT:	dir = 'n'; break;
	default:	return 0;
	}

	/* 方角の答えには、ShiftやCtrlと一緒でも、ただの方角を返す */
	if(!command_wait) return dir;
	if(GetKeyState(VK_CONTROL) < 0) return dir & 037;
	if(shift_pressed(key, lp)) return dir - 'a' + 'A';
	return dir;
}

WPARAM MessageLoop()
{
	MSG msg;
	HACCEL hAccel=LoadAccelerators(hInst,MAKEINTRESOURCE(IDR_ACCELERATOR));

	/* メッセージを処理 */
	if(PeekMessage(&msg,NULL,0,0,PM_REMOVE))
	{
		if(msg.message == WM_QUIT) return -1;

		/* Ctrl+Sなどのメニューのキーは、ここで済ませる。先に取り除いてあるので、
		 * 開いたダイアログや、ゲームのコマンドには届かない
		 */
		if(!TranslateAccelerator(hWnd,hAccel,&msg))
		{
			/* 移動に使ったテンキーの数字が、続けて回数として入力されないようにする。
			 * ページの切り替えも、続けて文字として届かないようにする
			 */
			if(msg.message != WM_KEYDOWN || !(move_key(msg.wParam,msg.lParam) || page_key(msg.wParam)))
				TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
	else WaitMessage();

	DestroyAcceleratorTable(hAccel);
	return msg.wParam;
}

short getcharWIN(){	return ch;}
void  charreset (){	ch = 0;}

/* 今押されているキーの、押しっぱなしによる繰り返しを無視する。
 * 一度離して押し直すか、別のキーを押すと元に戻る。
 */
static boolean repeat_blocked = 0;
void block_repeat(){	repeat_blocked = 1;}

/*************************************************************************/

/* メッセージファイルを読み込む
-：ファイルがないとかで開けない。
0：正常
+：その番号にエラーが。
 */
int read_mesg(char *strmesg)
{
	FILE *mesg_file;
	char buf[256];
	int i, n, s, e;

	if ((mesg_file = fopen(strmesg, "r")) == NULL) return -1;

	while (fgets(buf, 256, mesg_file) != NULL) /* 一行の最大文字数は 256byte まで */
	{
		if ((n = atoi(buf)) > 0 && n < 500)
		{
			/* " を探す */
			for (i = 0; i < 256 && buf[i] && buf[i] != '\"'; ++i);

			if(i< 256 && buf[i]) s = i + 1;
			else return n;

			/* " を探す */
			for (i = s; i < 256 && buf[i] && buf[i] != '\"'; ++i); 

			if(i< 256 && buf[i]) e = i - 1;
			else return n;

			/* メッセージ読み出し */
			for (i = 0; i < e-s+1 && i < 79; ++i) mesg[n][i] = buf[s + i];
			mesg[n][i] = '\0';
		}
	}
	return 0;
}

/* 効果音のメニューで、今の音量に印を付ける */
static void check_sound_menu()
{
	CheckMenuRadioItem(GetMenu(hWnd),IDM_SOUND0,IDM_SOUND3,IDM_SOUND0+sound_volume,MF_BYCOMMAND);
}

int loadINI()
{
	HDC hDC;
	TEXTMETRIC tm;
	HFONT hFont,hFontOld;
	int x,y;

	RECT rcWin;
	rcWin.left	= CW_USEDEFAULT;
	rcWin.top	= CW_USEDEFAULT;
	rcWin.right	= 640;
	rcWin.bottom= 480;

	iPoint = 12;
	hDC = GetDC(hWnd);
	memset(&lf,0,sizeof(LOGFONT));
	lf.lfHeight = -MulDiv(iPoint, GetDeviceCaps(hDC, LOGPIXELSY), 72);
	lf.lfWeight = FW_NORMAL;
	lf.lfCharSet = SHIFTJIS_CHARSET;
	lf.lfPitchAndFamily = DEFAULT_PITCH;
	strcpy(lf.lfFaceName,"ＭＳ ゴシック");
	ReleaseDC(hWnd,hDC);

	// Get Ini Data
	GetPrivateProfileStruct("CONFIG","RECT_WIN",&rcWin,sizeof(RECT),strini);
	GetPrivateProfileStruct("CONFIG","FONT",&lf,sizeof(LOGFONT),strini);

	GetPrivateProfileString("CONFIG","MESG","mesg.msg",strmesg,MAX_PATH,strini);
	GetPrivateProfileString("CONFIG","NAME","戦士",strdefname,30,strini);

	// Get Font Size
	hDC = GetDC(hWnd);
	hFont = CreateFontIndirect(&lf);
	hFontOld = (HFONT)SelectObject(hDC,hFont);

	GetTextMetrics(hDC,&tm);
	x = tm.tmAveCharWidth;
	y = tm.tmHeight;

	SelectObject(hDC,hFontOld);
	DeleteObject(hFont);
	DeleteObject(hFontOld);
	ReleaseDC(hWnd,hDC);

	// Window Size
	if(rcWin.left == CW_USEDEFAULT) /* 初回のみ中央 */
	{
		SetClientWindow(hWnd,WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX|WS_CAPTION,screen_width(x),screen_height(y));
		SetCenterWindow(hWnd,0);
	}
	else
	{
		SetClientWindow(hWnd,WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX|WS_CAPTION,screen_width(x),screen_height(y));
		SetWindowPos(hWnd,HWND_TOP,rcWin.left,rcWin.top,0,0,SWP_NOSIZE);
	}

	set_sound_volume(GetPrivateProfileInt("CONFIG","SOUND",2,strini)); /* 初回は「中」 */
	check_sound_menu();

	return 0;
}

int saveINI()
{
	char str[16];

	if(!IsZoomed(hWnd)&&!IsIconic(hWnd))
	{
		RECT rcWin;
		GetWindowRect(hWnd,&rcWin);
		WritePrivateProfileStruct("CONFIG","RECT_WIN",&rcWin,sizeof(RECT),strini);
	}

	WritePrivateProfileStruct("CONFIG","FONT",&lf,sizeof(LOGFONT),strini);

	WritePrivateProfileString("CONFIG","MESG",strmesg,strini);
	WritePrivateProfileString("CONFIG","NAME",strdefname,strini);

	sprintf(str,"%d",sound_volume);
	WritePrivateProfileString("CONFIG","SOUND",str,strini);

	return 0;
}

/**************************************************************************
	Procedure
**************************************************************************/

LRESULT CALLBACK WinProc(HWND hWnd,UINT msg,WPARAM wp,LPARAM lp)
{
	short bufferb[DROWS][DCOLS];
	short map_bufferb[DROWS][DCOLS];
	boolean map_screenb;

	static short clicked = 0;	/* ボタンを押したところにある持ち物の記号 */
	short letter;

	HDC hDC;
	PAINTSTRUCT ps;

	switch(msg)
	{
/**** コマンド系 ****/
	case WM_COMMAND:
		{
			switch(LOWORD(wp))
			{
			case IDM_OPEN:
				if(MessageBox(hWnd,"今のゲームはセーブされませんがよろしいですか？","確認",MB_YESNO) == IDNO) break;
				if(OpenFileDialog(hWnd,strfile,"","セーブデータを開く","Save Data(*.sav)\0*.sav\0All Files(*.*)\0*.*\0")) return 1;

				do_restore = 1;
				rest_file = strfile;
//				restore(rest_file);
				reset = RESET_LOAD;
				break;
			case IDM_SAVE:
				if(game_ended())
				{
					MessageBox(hWnd,"ゲームが終わっているので、セーブできません。","Rogue",0);
					break;
				}
				/* 画面の文字をそのままマップとしてセーブするので、一覧などが出ていると壊れる */
				if(!command_wait || !map_screen)
				{
					MessageBox(hWnd,"一覧や質問を閉じて、マップの画面に戻ってからセーブしてください。","Rogue",0);
					break;
				}
				save_game();
				break;
			case IDM_SCORE:
				memcpy(bufferb,buffer,DROWS*DCOLS*sizeof(short));
				memcpy(map_bufferb,map_buffer,DROWS*DCOLS*sizeof(short));
				map_screenb = map_screen;

				check_message();
				message("", 0); /* 一覧の最後でスペースを待つようにする */
				view_scores();

				memcpy(buffer,bufferb,DROWS*DCOLS*sizeof(short));
				memcpy(map_buffer,map_bufferb,DROWS*DCOLS*sizeof(short));
				map_screen = map_screenb;
				InvalidateRect(hWnd,0,1);
				break;

			case IDM_FONTDIALOG:
				{
					CHOOSEFONT cf;
					ZeroMemory(&cf, sizeof(CHOOSEFONT));
					cf.lStructSize = sizeof(CHOOSEFONT);
					cf.hwndOwner = hWnd;
					cf.lpLogFont = &lf;
					cf.iPointSize = iPoint;
					cf.hInstance = hInst;
					cf.Flags = CF_SCREENFONTS | CF_FIXEDPITCHONLY | CF_INITTOLOGFONTSTRUCT | CF_SELECTSCRIPT;

					if(ChooseFont(&cf))
					{
						TEXTMETRIC tm;
						HFONT hFont,hFontOld;
						int x,y;

						iPoint = cf.iPointSize / 10;

						// Get Font Size
						hDC = GetDC(hWnd);
						hFont = CreateFontIndirect(&lf);
						hFontOld = (HFONT)SelectObject(hDC,hFont);

						GetTextMetrics(hDC,&tm);
						x = tm.tmAveCharWidth;
						y = tm.tmHeight;

						SelectObject(hDC,hFontOld);
						DeleteObject(hFont);
						DeleteObject(hFontOld);
						ReleaseDC(hWnd,hDC);

						// Window Size
						SetClientWindow(hWnd,WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX|WS_CAPTION,screen_width(x),screen_height(y));
//						SetWindowPos(hWnd,HWND_TOP,rcWin.left,rcWin.top,0,0,SWP_NOSIZE);

						InvalidateRect(hWnd,0,1);
					}
				}break;

			case IDM_SOUND0:
			case IDM_SOUND1:
			case IDM_SOUND2:
			case IDM_SOUND3:
				set_sound_volume(LOWORD(wp)-IDM_SOUND0);
				check_sound_menu();
				play_sound(SOUND_GOLD);	/* 大きさがわかるように、試しに鳴らす */
				break;

			case IDM_CONFIG:	DialogBox(hInst,MAKEINTRESOURCE(IDD_CONFIG ),hWnd,(DLGPROC)DlgProc_Config ); break;
			case IDM_VERSION:	DialogBox(hInst,MAKEINTRESOURCE(IDD_VERSION),hWnd,(DLGPROC)DlgProc_Version); break;
			case IDM_QUIT:		PostMessage(hWnd,WM_CLOSE,0,0); break;
			default: break;
			}
		}break;

/**** 入力系 ****/
	case WM_KEYDOWN:
		/* 新しく押された。Shiftは、テンキーと一緒だと押したままでも届き直すことがあるので除く */
		if(!(HIWORD(lp) & KF_REPEAT) && wp != VK_SHIFT) repeat_blocked = 0;
		if(repeat_blocked) break;

		if(page_key(wp))
		{
			next_pack_page();
			refreshw();
		}
		else if(move_key(wp,lp)) ch = move_key(wp,lp);
		break;
	case WM_CHAR:
		if(repeat_blocked && (HIWORD(lp) & KF_REPEAT)) break;

		switch(wp)
		{
/*		case '1': ch='b'; break;
		case '2': ch='j'; break;
		case '3': ch='n'; break;
		case '4': ch='h'; break;
		case '6': ch='l'; break;
		case '7': ch='y'; break;
		case '8': ch='k'; break;
		case '9': ch='u'; break;
*/		default:  ch=wp; break;
		}
		break;
	case WM_LBUTTONDOWN:
		/* 持ち物の上なら、ボタンを離したときにメニューを出す。それ以外はスペースの代わり */
		clicked = pack_at((short)LOWORD(lp),(short)HIWORD(lp));
		if(!clicked) ch=' ';
		break;
	case WM_LBUTTONUP:
		letter = clicked;
		clicked = 0;
		if(letter && letter == pack_at((short)LOWORD(lp),(short)HIWORD(lp))) ch = pack_menu(letter);
		break;

/**** 描画系 ****/
	case WM_PAINT:
		{
			hDC=BeginPaint(hWnd,&ps);

			refreshw();

			EndPaint(hWnd,&ps);
		}break;
	/* 自分で描くのは、持ち物のメニューの一番上に出す名前だけ */
	case WM_MEASUREITEM:
		measure_menu_title((MEASUREITEMSTRUCT *)lp);
		return TRUE;
	case WM_DRAWITEM:
		draw_menu_title((DRAWITEMSTRUCT *)lp);
		return TRUE;

/**** 作成・破棄系 ****/
	case WM_CLOSE:
		{
			/* ゲームが終わって、墓やスコア一覧を出しているときは確かめない */
			if(!game_ended() && MessageBox(hWnd,"セーブせずに終了しますか？","Rogue",MB_YESNO) == IDNO) return 1;
			close_game();
		}break;
	case WM_DESTROY:
		{
			PostQuitMessage(0);
			exit(0);
		}break;

	default: return DefWindowProc(hWnd,msg,wp,lp);
	}
	return 0;
}

BOOL CALLBACK DlgProc_Version(HWND hDlg,UINT msg,WPARAM wp,LPARAM lp)
{
	switch(msg)
	{
	case WM_INITDIALOG:
		SetCenterWindow(hDlg,hWnd);
		SetWindowText(GetDlgItem(hDlg,IDC_VERTITLE),strAppName);
		break;
	case WM_COMMAND:
		if(LOWORD(wp) != IDCANCEL) return FALSE;
		EndDialog(hDlg,FALSE);
		break;
	default: return FALSE;
	}
	return TRUE;
}

BOOL CALLBACK DlgProc_Name(HWND hDlg,UINT msg,WPARAM wp,LPARAM lp) 
{
	switch(msg)
	{
	case WM_INITDIALOG:
		SetCenterWindow(hDlg,hWnd);
		SetDlgItemText(hDlg,IDC_NAMEMSG,mesg[13]);
		SetDlgItemText(hDlg,IDC_NAME,login_name);
		SendMessage(GetDlgItem(hDlg,IDC_NAME),EM_LIMITTEXT,30,0);
		break;
	case WM_COMMAND:
		switch(LOWORD(wp))
		{
		case IDCANCEL:
			GetDlgItemText(hDlg,IDC_NAME,login_name,30);
			EndDialog(hDlg,LOWORD(wp));
			break;
		default: return FALSE;
		}
		break;
	default: return FALSE;
	}
	return TRUE;
}

BOOL CALLBACK DlgProc_Config(HWND hDlg,UINT msg,WPARAM wp,LPARAM lp) 
{
	switch(msg)
	{
	case WM_INITDIALOG:
		SetFocus(GetDlgItem(hDlg,IDOK));
		SetDlgItemText(hDlg,IDC_MESG,strmesg);
		SetDlgItemText(hDlg,IDC_NAME,strdefname);
		break;
	case WM_COMMAND:
		switch(LOWORD(wp))
		{
		case IDOK:
			GetDlgItemText(hDlg,IDC_MESG,strmesg,MAX_PATH);
			GetDlgItemText(hDlg,IDC_NAME,strdefname,30);
			EndDialog(hDlg,LOWORD(wp));
			break;
		case IDCANCEL:	EndDialog(hDlg,LOWORD(wp)); break;
		default:		return FALSE;
		}
		break;
	default: return FALSE;
	}
	return TRUE;
}

/*************************************************************************/

/* ウィンドウサイズを設定 */
void SetClientWindow(HWND hw,DWORD s,int w,int h)
{
	RECT rc;
	int cx,cy;

	rc.left = rc.top = 0;
	rc.right = w; rc.bottom = h;
	AdjustWindowRectEx(&rc,s,1,0); /* メニュー有りで */

	cx=rc.right  - rc.left;
	cy=rc.bottom - rc.top ;
	SetWindowPos(hw,HWND_TOP,0,0,cx,cy,SWP_NOMOVE);
}

/* ウィンドウを画面中央に表示 */
void SetCenterWindow(HWND hw,HWND hwD)
{
	HWND hwDesk;
	RECT rcDesk,rcWnd;
	int x,y;
	
	hwDesk=hwD?hwD:GetDesktopWindow(); /* hwD が 0 なら画面中央 */

	GetWindowRect(hwDesk,&rcDesk);
	GetWindowRect(hw    ,&rcWnd );

	x=(rcDesk.right-rcDesk.left) /2 + rcDesk.left - (rcWnd.right-rcWnd.left) /2;
	y=(rcDesk.bottom-rcDesk.top) /2 + rcDesk.top  - (rcWnd.bottom-rcWnd.top) /2;
	SetWindowPos(hw,HWND_TOP,x,y,0,0,SWP_NOSIZE);
}

/* ファイルを選ぶ画面で別のフォルダを開くと、作業フォルダもそこへ移ることがある。
 * rogue.sco などを別の場所に作らないように、選んだあとで元に戻す。
 */
int OpenFileDialog(HWND hWnd,char *szFile,char *szDir,char *szTitle,char *Filter)
{
	char cwd[MAX_PATH];
	BOOL ok;
	OPENFILENAME ofn;
	ZeroMemory(&ofn,sizeof(OPENFILENAME));
	ofn.lStructSize		=sizeof(OPENFILENAME);
	ofn.hwndOwner		=hWnd;
	ofn.lpstrFilter		=Filter;
	ofn.lpstrFile		=szFile;
	ofn.nMaxFile		=MAX_PATH;
	ofn.lpstrInitialDir	=(szFile[0])?"":szDir;
	ofn.lpstrTitle		=szTitle;
	ofn.Flags			=OFN_HIDEREADONLY|OFN_FILEMUSTEXIST|OFN_EXPLORER;

	GetCurrentDirectory(MAX_PATH,cwd);
	ok = GetOpenFileName(&ofn);
	SetCurrentDirectory(cwd);
	return !ok;
}

int SaveFileDialog(HWND hWnd,char *strFile,char *strDir,char *strTitle,char *Filter,char *strExt)
{
	char cwd[MAX_PATH];
	BOOL ok;
	OPENFILENAME ofn;
	ZeroMemory(&ofn,sizeof(OPENFILENAME));
	ofn.lStructSize		=sizeof(OPENFILENAME);
	ofn.hwndOwner		=hWnd;
	ofn.lpstrFilter		=Filter;
	ofn.lpstrFile		=strFile;
	ofn.nMaxFile		=MAX_PATH;
	ofn.lpstrInitialDir	=(strFile[0])?"":strDir;
	ofn.lpstrTitle		=strTitle;
	ofn.lpstrDefExt		=strExt;
	ofn.Flags			=OFN_HIDEREADONLY|OFN_FILEMUSTEXIST|OFN_EXPLORER|OFN_OVERWRITEPROMPT|OFN_EXTENSIONDIFFERENT;

	GetCurrentDirectory(MAX_PATH,cwd);
	ok = GetSaveFileName(&ofn);
	SetCurrentDirectory(cwd);
	return !ok;
}

