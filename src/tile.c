/*
 * tile.c
 *
 * マップの1マスを正方形の画像(タイル)で描画する。
 *
 * タイル画像は tiles.bmp から読む。横16枚×縦6枚のタイルを、文字コード順
 * (左上が0x20の空白、右下が0x7fの魔法の矢)に並べた1枚の画像で、
 * タイルの一辺は画像の幅の1/16になる。色も画像のものをそのまま使う。
 * 抜き色(KEY_COLOR)の点は透けて、下の地形が見える。
 *
 * tiles.bmp がなければ、文字を描いたタイル画像を作って保存する。
 */

#include <stdlib.h>
#include "rogue.h"

extern HWND hWnd;

#define SHEET_COLS	16		/* タイル画像に並べる枚数 */
#define SHEET_ROWS	6
#define TILE_COUNT	(SHEET_COLS*SHEET_ROWS)
#define TILE_FIRST	' '		/* 左上のタイルの文字コード */

#define GLYPH_SIZE	16		/* 文字から作るタイルの一辺 */
#define TILE_MAX	128		/* 読み込めるタイルの一辺の上限 */

#define KEY_COLOR	RGB(255,0,255)	/* 抜き色 */
#define GLYPH_MAGENTA	RGB(255,64,255)	/* 文字が抜き色と重なるときに、代わりに使う色 */

static const char tile_file[] = "tiles.bmp";

int tile_size = GLYPH_SIZE;	/* タイルの一辺 */
static HDC hTileDC = 0;		/* タイル画像を選択したままのDC */
static HBITMAP hMaskBmp = 0;	/* タイル画像のうち、draw_sprite()で描かない点を1にしたもの */
static char keyed[TILE_COUNT];	/* 抜き色の点があるタイルは1 */

/* 画面バッファの色番号(WHITE～RCYAN)に対応する文字色と背景色 */
const COLORREF attr_fg[ATTRS] = {
	0x00FFFFFF, 0x000000FF, 0x0000FF00, 0x0000FFFF,	/* white red green yellow */
	0x00FF0000, 0x00FF00FF, 0x00FFFF00, 0x00FFFFFF,	/* blue magenta cyan - */
	0x00000000, 0x00FFFF00, 0x00FF00FF, 0x00FF0000,	/* 以下は反転色 */
	0x0000FFFF, 0x0000FF00, 0x000000FF, 0x00FFFFFF
};
const COLORREF attr_bg[ATTRS] = {
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00FFFFFF, 0x000000FF, 0x0000FF00, 0x0000FFFF,
	0x00FF0000, 0x00FF00FF, 0x00FFFF00, 0x00000000
};

/* タイルに描く半角文字 */
static char glyph_char(int ch)
{
	if(ch == '.') return '\xA5';		/* 床。ピリオドだとマスの下に寄るので、中黒にする */
	if(ch == MISSILE_TILE) return '*';
	return (char)ch;
}

/* 文字から作るタイルの色番号 */
static int glyph_attr(int ch)
{
	if(ch == '~') return RRED;			/* 炎 */
	if(ch == MISSILE_TILE) return RED;
	return (c_attr[ch] & 0x0f00) >> 8;
}

/* 文字を描いたタイル画像を作る */
static HBITMAP make_tiles(HDC hDC)
{
	HDC dc;
	HBITMAP bmp,bmpOld;
	HFONT hFont,hFontOld;
	RECT rc;
	int i,attr;
	char c;

	init_color();	/* c_attrを使うため。ゲームの初期化はまだなので既定の色になる */

	dc = CreateCompatibleDC(hDC);
	bmp = CreateCompatibleBitmap(hDC,GLYPH_SIZE*SHEET_COLS,GLYPH_SIZE*SHEET_ROWS);
	bmpOld = (HBITMAP)SelectObject(dc,bmp);
	hFont = CreateFont(GLYPH_SIZE,0,0,0,FW_NORMAL,0,0,0,SHIFTJIS_CHARSET,
		OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,
		FIXED_PITCH|FF_MODERN,"ＭＳ ゴシック");
	hFontOld = (HFONT)SelectObject(dc,hFont);
	SetTextAlign(dc,TA_CENTER|TA_TOP);

	for(i=0;i<TILE_COUNT;i++)
	{
		c = glyph_char(TILE_FIRST+i);
		attr = glyph_attr(TILE_FIRST+i);
		SetTextColor(dc,attr_fg[attr] == KEY_COLOR ? GLYPH_MAGENTA : attr_fg[attr]);
		SetBkColor(dc,attr_bg[attr]);

		rc.left = GLYPH_SIZE*(i%SHEET_COLS); rc.right  = rc.left + GLYPH_SIZE;
		rc.top  = GLYPH_SIZE*(i/SHEET_COLS); rc.bottom = rc.top  + GLYPH_SIZE;
		ExtTextOut(dc,rc.left+GLYPH_SIZE/2,rc.top,ETO_OPAQUE|ETO_CLIPPED,&rc,&c,1,NULL);
	}

	SelectObject(dc,hFontOld);
	SelectObject(dc,bmpOld);
	DeleteObject(hFont);
	DeleteDC(dc);

	tile_size = GLYPH_SIZE;
	return bmp;
}

/* make_tilesで作った画像を、24bitのBMPで tiles.bmp に保存する */
static void save_tiles(HDC hDC,HBITMAP bmp)
{
	BITMAPFILEHEADER fh;
	BITMAPINFO bi;
	FILE *fp;
	char *bits;
	int w = GLYPH_SIZE*SHEET_COLS, h = GLYPH_SIZE*SHEET_ROWS;
	int size = w*3*h;	/* 幅が4の倍数なので、行末の詰め物はない */

	ZeroMemory(&bi,sizeof(bi));
	bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth = w;
	bi.bmiHeader.biHeight = h;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 24;
	bi.bmiHeader.biCompression = BI_RGB;
	bi.bmiHeader.biSizeImage = size;

	ZeroMemory(&fh,sizeof(fh));
	fh.bfType = 0x4D42;		/* "BM" */
	fh.bfOffBits = sizeof(BITMAPFILEHEADER)+sizeof(BITMAPINFOHEADER);
	fh.bfSize = fh.bfOffBits+size;

	bits = malloc(size);
	if(!bits) return;

	if(GetDIBits(hDC,bmp,0,h,bits,&bi,DIB_RGB_COLORS) == h
	&& (fp = fopen(tile_file,"wb")) != NULL)
	{
		fwrite(&fh,sizeof(BITMAPFILEHEADER),1,fp);
		fwrite(&bi.bmiHeader,sizeof(BITMAPINFOHEADER),1,fp);
		fwrite(bits,size,1,fp);
		fclose(fp);
	}
	free(bits);
}

/* tiles.bmp を読み、tile_sizeを決める。読めないか大きさがおかしければ0を返す */
static HBITMAP read_tiles()
{
	HBITMAP bmp;
	BITMAP bm;

	bmp = (HBITMAP)LoadImage(NULL,tile_file,IMAGE_BITMAP,0,0,LR_LOADFROMFILE);
	if(!bmp) return 0;

	GetObject(bmp,sizeof(BITMAP),&bm);
	if(bm.bmWidth % SHEET_COLS != 0 || bm.bmWidth > TILE_MAX*SHEET_COLS
	|| bm.bmWidth*SHEET_ROWS != bm.bmHeight*SHEET_COLS)
	{
		DeleteObject(bmp);
		return 0;
	}

	tile_size = bm.bmWidth/SHEET_COLS;
	return bmp;
}

/* i番目のタイルに抜き色の点があれば1を返す */
static int has_key(int i)
{
	int left = tile_size*(i%SHEET_COLS), top = tile_size*(i/SHEET_COLS);
	int x,y;

	for(y=top;y<top+tile_size;y++)
		for(x=left;x<left+tile_size;x++)
			if(GetPixel(hTileDC,x,y) == KEY_COLOR) return 1;
	return 0;
}

/* keyed と hMaskBmp を作る。抜き色のないタイルは、背景に床が描き込まれているものとして、
 * 床のタイルと同じ色の点を1にする。
 */
static void make_mask(HDC hDC)
{
	HDC dc,maskDC;
	HBITMAP bmp,bmpOld,maskOld;
	int floor_x = tile_size*(('.'-TILE_FIRST)%SHEET_COLS);
	int floor_y = tile_size*(('.'-TILE_FIRST)/SHEET_COLS);
	int w = tile_size*SHEET_COLS, h = tile_size*SHEET_ROWS;
	int i,x,y;

	dc = CreateCompatibleDC(hDC);
	bmp = CreateCompatibleBitmap(hDC,w,h);
	bmpOld = (HBITMAP)SelectObject(dc,bmp);
	maskDC = CreateCompatibleDC(hDC);
	hMaskBmp = CreateBitmap(w,h,1,1,NULL);
	maskOld = (HBITMAP)SelectObject(maskDC,hMaskBmp);

	/* 床を敷き詰めた画像とのXORをとると、同じ色の点だけが黒になる */
	for(i=0;i<TILE_COUNT;i++)
		BitBlt(dc,tile_size*(i%SHEET_COLS),tile_size*(i/SHEET_COLS),tile_size,tile_size,
			hTileDC,floor_x,floor_y,SRCCOPY);
	BitBlt(dc,0,0,w,h,hTileDC,0,0,SRCINVERT);

	/* 白黒への変換では、元のDCの背景色と同じ点が1、ほかが0になる */
	SetBkColor(dc,RGB(0,0,0));
	BitBlt(maskDC,0,0,w,h,dc,0,0,SRCCOPY);

	/* 抜き色のあるタイルだけ、抜き色の点を1にしたものに置き換える */
	SetBkColor(hTileDC,KEY_COLOR);
	for(i=0;i<TILE_COUNT;i++)
	{
		keyed[i] = (char)has_key(i);
		if(!keyed[i]) continue;

		x = tile_size*(i%SHEET_COLS);
		y = tile_size*(i/SHEET_COLS);
		BitBlt(maskDC,x,y,tile_size,tile_size,hTileDC,x,y,SRCCOPY);
	}

	SelectObject(maskDC,maskOld);
	DeleteDC(maskDC);
	SelectObject(dc,bmpOld);
	DeleteObject(bmp);
	DeleteDC(dc);
}

/* タイル画像を用意する。画面の大きさはtile_sizeで決まるので、起動時に最初に呼ぶ */
void load_tiles()
{
	HDC hDC;
	HBITMAP bmp;

	hDC = GetDC(hWnd);

	if(GetFileAttributes(tile_file) == INVALID_FILE_ATTRIBUTES)
	{
		bmp = make_tiles(hDC);
		save_tiles(hDC,bmp);
	}
	else if(!(bmp = read_tiles()))
	{
		MessageBox(0,"tiles.bmp を読み込めません。\n"
			"正方形のタイルを、横16枚×縦6枚に並べたBMPにしてください。\n"
			"タイルの一辺は、128ドットまでです。\n\n"
			"代わりに文字のタイルを使います。","Rogue",0);
		bmp = make_tiles(hDC);
	}

	hTileDC = CreateCompatibleDC(hDC);
	SelectObject(hTileDC,bmp);
	make_mask(hDC);

	ReleaseDC(hWnd,hDC);
}

/* 文字chのタイルを、左上が(x,y)になるように描く。抜き色の点は描かない */
void draw_tile(HDC hDC,int x,int y,int ch)
{
	int i = ch - TILE_FIRST;

	if(i < 0 || i >= TILE_COUNT) return;

	if(keyed[i])
		draw_sprite(hDC,x,y,ch);
	else
		BitBlt(hDC,x,y,tile_size,tile_size,
			hTileDC,tile_size*(i%SHEET_COLS),tile_size*(i/SHEET_COLS),SRCCOPY);
}

/* マップの1マスを描く。抜き色で透けるところには、地形ground(0なら不明)を描く。
 * わなのように地形も透けるなら、さらにその下にbaseを描く。baseは床か通路か空白。
 * ドアの上に何かあるときは、閉まったドアに重なって見えないように、ドアの代わりにbaseを描く。
 */
void draw_map_tile(HDC hDC,int x,int y,int ch,int ground,int base)
{
	int i = ch - TILE_FIRST, g;

	if(!ground || ground == '.' || (ground == '+' && ch != '+')) ground = base;
	g = ground - TILE_FIRST;

	if(i < 0 || i >= TILE_COUNT || g < 0 || g >= TILE_COUNT) return;

	if(keyed[i] && ch != ' ')
	{
		if(keyed[g]) draw_tile(hDC,x,y,base);
		if(ground != ch) draw_tile(hDC,x,y,ground);
	}
	draw_tile(hDC,x,y,ch);
}

/* 文字chのタイルのうち、背景(抜き色か、なければ床と同じ色)でない点だけを描く */
void draw_sprite(HDC hDC,int x,int y,int ch)
{
	int i = ch - TILE_FIRST;
	int sx = tile_size*(i%SHEET_COLS), sy = tile_size*(i/SHEET_COLS);

	if(i < 0 || i >= TILE_COUNT) return;

	/* 0x00AA0029は、描く先をそのまま残すラスタオペレーション */
	MaskBlt(hDC,x,y,tile_size,tile_size,hTileDC,sx,sy,hMaskBmp,sx,sy,
		MAKEROP4(0x00AA0029,SRCCOPY));
}
