/*
 * sound.c
 *
 * 効果音を鳴らす。
 *
 * 音は sound フォルダの WAV から、1つの音につき1ファイル読む。ファイルがない、
 * 鳴らせない形式、音の出る装置がない、というときは、その音だけを黙って鳴らさない。
 *
 * PlaySound()は1度に1つしか鳴らせず、レベルが上がった音などが次の攻撃の音で
 * 切れてしまうので、音ごとに出力を1つずつ開いて重ねる。
 *
 * 画面やメッセージでわからないことを、音で知らせないようにする。鳴らす場所を
 * 足すときは、同じ表示になる別の出来事と、鳴り方に違いが出ないかを確かめること。
 */

#include <stdlib.h>
#include <string.h>
#include "rogue.h"
#include <mmsystem.h>

/* build.batを使わずにビルドする人が、リンクの指定を足さなくて済むように */
#pragma comment(lib,"winmm.lib")

extern int reset;

#define WAV_MAX (16*1024*1024)	/* 読み込むファイルの大きさの上限 */

/* ファイル名。rogue.hのSOUND_HITなどと同じ順に並べる */
static const char *sound_names[SOUNDS] = {
	"hit", "miss", "kill", "hurt",
	"throw", "zap", "flame",
	"pickup", "gold",
	"drink", "read", "eat", "equip",
	"stairs", "levelup",
	"trap", "teleport",
	"search", "found",
	"hungry", "death", "win"
};

/* 音量の設定ごとの、元の波形に対する大きさ(%) */
static const int volume_percent[SOUND_VOLUMES] = { 0, 25, 50, 100 };

static struct sound {
	char *file;		/* 読み込んだファイル。鳴らせない音は0 */
	WAVEFORMATEX format;
	WAVEHDR header;		/* 波形の場所。fileの中を指す */
	HWAVEOUT out;		/* 最初に鳴らすときに開く。開いていなければ0 */
} sounds[SOUNDS];

int sound_volume = 0;	/* 0(なし)～SOUND_VOLUMES-1(大) */

/* 読み込んだWAVから形式と波形を探し、波形の大きさをpercentに合わせる。
 * 鳴らせない形式なら0を返す。
 */
static boolean parse_wav(struct sound *s,DWORD size,int percent)
{
	BYTE *p = (BYTE *)s->file;
	BYTE *data = 0;
	WAVEFORMATEX *f = &s->format;
	short *wide;
	DWORD pos,len,i,data_len = 0;

	if(size < 12 || memcmp(p,"RIFF",4) || memcmp(p+8,"WAVE",4)) return 0;

	ZeroMemory(f,sizeof(WAVEFORMATEX));
	for(pos=12;pos+8<=size;pos+=8+len+(len&1))
	{
		/* 書いてある長さが間違っていても、ファイルの外は読まない */
		memcpy(&len,p+pos+4,4);
		len = min(len,size-pos-8);

		if(!memcmp(p+pos,"fmt ",4) && len >= 16)
			memcpy(f,p+pos+8,16);	/* cbSizeの前まで */
		else if(!memcmp(p+pos,"data",4) && !data)
		{
			data = p+pos+8;
			data_len = len;
		}
	}

	if(!data || f->wFormatTag != WAVE_FORMAT_PCM || !f->nSamplesPerSec) return 0;
	if(f->nChannels != 1 && f->nChannels != 2) return 0;
	if(f->wBitsPerSample != 8 && f->wBitsPerSample != 16) return 0;

	f->nBlockAlign = f->nChannels*f->wBitsPerSample/8;
	f->nAvgBytesPerSec = f->nSamplesPerSec*f->nBlockAlign;
	data_len -= data_len%f->nBlockAlign;
	if(!data_len) return 0;

	if(f->wBitsPerSample == 16)
	{
		wide = (short *)data;
		for(i=0;i<data_len/2;i++) wide[i] = (short)(wide[i]*percent/100);
	}
	else	/* 8bitは、128が無音 */
		for(i=0;i<data_len;i++) data[i] = (BYTE)(128+((int)data[i]-128)*percent/100);

	ZeroMemory(&s->header,sizeof(WAVEHDR));
	s->header.lpData = (LPSTR)data;
	s->header.dwBufferLength = data_len;
	return 1;
}

static void load_sound(struct sound *s,const char *name,int percent)
{
	char path[64];
	FILE *fp;
	long size;

	sprintf(path,"sound\\%s.wav",name);
	if((fp = fopen(path,"rb")) == NULL) return;

	fseek(fp,0,SEEK_END);
	size = ftell(fp);
	fseek(fp,0,SEEK_SET);

	if(size > 0 && size <= WAV_MAX && (s->file = malloc(size)) != NULL)
	{
		if(fread(s->file,1,size,fp) != (size_t)size || !parse_wav(s,size,percent))
		{
			free(s->file);
			s->file = 0;
		}
	}
	fclose(fp);
}

static boolean open_out(struct sound *s)
{
	if(waveOutOpen(&s->out,WAVE_MAPPER,&s->format,0,0,CALLBACK_NULL) != MMSYSERR_NOERROR)
	{
		s->out = 0;
		return 0;
	}

	s->header.dwFlags = 0;
	if(waveOutPrepareHeader(s->out,&s->header,sizeof(WAVEHDR)) != MMSYSERR_NOERROR)
	{
		waveOutClose(s->out);
		s->out = 0;
		return 0;
	}
	return 1;
}

static void close_out(struct sound *s)
{
	if(!s->out) return;

	waveOutReset(s->out);
	waveOutUnprepareHeader(s->out,&s->header,sizeof(WAVEHDR));
	waveOutClose(s->out);
	s->out = 0;
}

/* 音量を変える。波形の大きさを直すために、ファイルを読み直す */
void set_sound_volume(int level)
{
	int i;

	sound_volume = min(max(level,0),SOUND_VOLUMES-1);

	for(i=0;i<SOUNDS;i++)
	{
		close_out(&sounds[i]);
		free(sounds[i].file);
		sounds[i].file = 0;
		if(sound_volume) load_sound(&sounds[i],sound_names[i],volume_percent[sound_volume]);
	}
}

/* 音を鳴らし始めて、終わりを待たずに戻る。同じ音が鳴っている途中なら、最初から鳴らし直す */
void play_sound(int id)
{
	struct sound *s = &sounds[id];
	int i;

	if(reset) return;	/* slide_attack()と同じ */
	if(!s->file) return;

	/* イヤホンを抜き差ししたときなど、前に開いた出力が使えなくなっていたら、開き直す */
	for(i=0;i<2;i++)
	{
		if(!s->out && !open_out(s)) return;

		waveOutReset(s->out);
		if(waveOutWrite(s->out,&s->header,sizeof(WAVEHDR)) == MMSYSERR_NOERROR) return;
		close_out(s);
	}
}
