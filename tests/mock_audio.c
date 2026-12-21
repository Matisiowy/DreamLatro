#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "dc/sound/sound.h"
#include "dc/sound/sfxmgr.h"
#include "dc/sound/stream.h"
#include "audio.h"
extern unsigned char juice_sfx_pcm[],juice_music_pcm[];
static int started,stream,active,loads,unloads,plays,polls,wrapped;
static unsigned pos;
static snd_stream_callback_t cb;
static int effect_count[SFX_COUNT];
int snd_init(void){started=1;return 0;}
void snd_shutdown(void){assert(loads==unloads);assert(!stream);started=0;}
sfxhnd_t snd_sfx_load_raw_buf(char *data,size_t bytes,uint32_t rate,uint16_t bits,uint16_t channels){
    assert(started&&loads<SFX_COUNT&&data==(char*)juice_sfx_pcm+audio_regions[loads][0]&&bytes==audio_regions[loads][1]);
    assert(bytes%32==0&&bytes/2<=65534&&rate==AUDIO_RATE&&bits==16&&channels==1);return ++loads;
}
int snd_sfx_play(sfxhnd_t h,int vol,int pan){assert(h>0&&h<=SFX_COUNT&&vol>0&&vol<=255&&pan>=0&&pan<=255);plays++;effect_count[h-1]++;return h;}
void snd_sfx_stop_all(void){}
void snd_sfx_unload(sfxhnd_t h){assert(h&&h<=SFX_COUNT);unloads++;}
int snd_stream_init(void){assert(started);stream=1;return 0;}
void snd_stream_shutdown(void){assert(!active);stream=0;}
snd_stream_hnd_t snd_stream_alloc(snd_stream_callback_t callback,int buf){assert(stream&&buf==32768);cb=callback;return 0;}
void snd_stream_start(snd_stream_hnd_t h,uint32_t r,int st){assert(h==0&&r==22050&&st);active=1;pos=0;}
void snd_stream_stop(snd_stream_hnd_t h){assert(h==0);active=0;}
void snd_stream_destroy(snd_stream_hnd_t h){assert(h==0&&!active);}
int snd_stream_poll(snd_stream_hnd_t h){
    assert(active&&h==0);int got=0,n=8192;const unsigned char *p=cb(h,n,&got);assert(p&&got==n);
    for(int i=0;i<got;i++){assert(p[i]==juice_music_pcm[pos]);pos++;if(pos==705600u){pos=0;wrapped++;}}
    polls++;return 0;
}
void snd_stream_volume(snd_stream_hnd_t h,int vol){assert(h==0&&vol>=0&&vol<=255);}
void mock_audio_report(void){
    assert(loads==SFX_COUNT&&unloads==SFX_COUNT&&wrapped>0&&plays>0);
    assert(effect_count[SFX_PLAY]&&effect_count[SFX_CHIP0]&&effect_count[SFX_WIN]&&effect_count[SFX_LOSE]&&effect_count[SFX_DISCARD]&&effect_count[SFX_BUY]&&effect_count[SFX_JOKER]);
    printf("PASS audio mock: %d effects loaded, %d plays, %d stream polls, %d exact loop wraps\n",loads,plays,polls,wrapped);
}
