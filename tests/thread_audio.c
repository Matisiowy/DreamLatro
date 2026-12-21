#include <assert.h>
#include <stdio.h>
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>
#include <kos.h>
#include "audio.h"
#include "dc/sound/sound.h"
#include "dc/sound/sfxmgr.h"
#include "dc/sound/stream.h"
static snd_stream_callback_t cb;
static atomic_int polls,disc1,disc2,plays;
static int loads,active;
unsigned char juice_sfx_pcm[SFX_BYTES];
unsigned char juice_music_pcm[705600];
int snd_init(void){return 0;}
void snd_shutdown(void){}
sfxhnd_t snd_sfx_load_raw_buf(char *data,size_t bytes,uint32_t rate,uint16_t bits,uint16_t channels){(void)data;(void)bytes;(void)rate;(void)bits;(void)channels;return ++loads;}
int snd_sfx_play(sfxhnd_t h,int vol,int pan){(void)h;(void)vol;(void)pan;plays++;return 0;}
void snd_sfx_stop_all(void){}
void snd_sfx_unload(sfxhnd_t h){(void)h;}
int snd_stream_init(void){return 0;}
void snd_stream_shutdown(void){}
snd_stream_hnd_t snd_stream_alloc(snd_stream_callback_t c,int n){(void)n;cb=c;return 0;}
void snd_stream_start(snd_stream_hnd_t h,uint32_t rate,int stereo){assert(h==0&&rate==22050&&stereo);active=1;}
void snd_stream_stop(snd_stream_hnd_t h){(void)h;active=0;}
void snd_stream_destroy(snd_stream_hnd_t h){(void)h;}
void snd_stream_volume(snd_stream_hnd_t h,int vol){(void)h;assert(vol>=0&&vol<=255);}
int snd_stream_poll(snd_stream_hnd_t h){
 assert(active);int got;const unsigned char *p=cb(h,440,&got);assert(got==440);if(p[0]==0x11)disc1++;if(p[0]==0x22)disc2++;polls++;return 0;
}
int main(void){
 audio_init();
 for(int i=0;i<100&&audio_disc_state()!=2;i++)thd_sleep(10);
 assert(audio_disc_state()==2);audio_play(SFX_SELECT,128);
 int before=polls;thd_sleep(600);assert(polls-before>40&&disc1>0&&plays>0);
 audio_track_change(1);
 for(int i=0;i<100&&!disc2;i++)thd_sleep(10);
 assert(disc2>0&&audio_track_index()==1&&audio_underruns()==0);
 audio_shutdown();
 puts("PASS: threaded reader + AICA poll mock, main-thread stall 600ms, manual track switch, queued SFX, no underruns");
}
