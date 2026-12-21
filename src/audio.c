#include "audio.h"
#include "music_ring.h"
#include <dc/sound/sound.h>
#include <dc/sound/sfxmgr.h>
#include <dc/sound/stream.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#ifndef DREAMLATRO_HOST_TEST
#include <kos.h>
static mutex_t guard=MUTEX_INITIALIZER;
#define LOCK() mutex_lock(&guard)
#define UNLOCK() mutex_unlock(&guard)
static kthread_t *player_thread,*reader_thread;
#else
#define LOCK() ((void)0)
#define UNLOCK() ((void)0)
#endif
extern unsigned char juice_sfx_pcm[],juice_music_pcm[];
#define FALLBACK_BYTES 705600u
#define MUSIC_RATE 22050
#define TRACKS 23
#ifndef MUSIC_DISC_DIR
#define MUSIC_DISC_DIR "/cd/music"
#endif
static const char *names[TRACKS]={"Americano","Apple Pie","Bagels","Cafe Frappe","Cappuccino","Caramel Macchiato","Carrot Cake","Champagne","Chantilly","Chocolate","Coffee Liqueur","Cookie","Creamer","Croissant","Decaffeinato","Donut","Latte Coco","Latte Macchiato","Metropolitan","Milkshake","Mocaccino","Sofa","Vanilla Shake"};
static sfxhnd_t handles[SFX_COUNT];
static snd_stream_hnd_t music=SND_STREAM_INVALID;
static int initialized,stream_initialized,running;
static int music_level=40,sfx_level=75,option_cursor,theme;
static int disc_state,track,requested;
static unsigned revision,underruns,music_pos;
static MusicRing ring;
static unsigned char music_buffer[64*1024] __attribute__((aligned(32)));
#ifndef DREAMLATRO_HOST_TEST
static unsigned char disc_chunk[16*1024] __attribute__((aligned(32)));
typedef struct {int effect,volume,pan;} Event;
static Event events[64];
static unsigned event_read,event_write,event_count;
#endif
static void fallback(unsigned char *dst,unsigned n){
 while(n){unsigned take=FALLBACK_BYTES-music_pos;if(take>n)take=n;
 memcpy(dst,juice_music_pcm+music_pos,take);dst+=take;n-=take;music_pos=(music_pos+take)%FALLBACK_BYTES;}
}
static void *music_callback(snd_stream_hnd_t h,int req,int *got){
 (void)h;
 if(req<=0){*got=0;return music_buffer;}
 unsigned n=(unsigned)req;if(n>sizeof music_buffer)n=sizeof music_buffer;
 LOCK();
 int state=disc_state;size_t count=0;
 if(state==2){count=music_ring_read(&ring,music_buffer,n);if(count<n)underruns++;}
 UNLOCK();
 if(state==2){if(count<n)memset(music_buffer+count,0,n-count);}
 else if(state==1)memset(music_buffer,0,n); /* buffer new track */
 else fallback(music_buffer,n);
 *got=(int)n;return music_buffer;
}
#ifndef DREAMLATRO_HOST_TEST
static void *reader(void *unused){
 (void)unused;FILE *f=NULL;unsigned seen=~0u;int current=0;int filled=0;
 for(;;){
  LOCK();int live=running;unsigned rev=revision;int want=requested;size_t free_bytes=MUSIC_RING_CAP-ring.used;UNLOCK();
  if(!live)break;
  if(seen!=rev){
   if(f)fclose(f);
   f=NULL;current=want;seen=rev;filled=0;
   LOCK();if(revision==seen){music_ring_reset(&ring);disc_state=1;}UNLOCK();
  }
  if(!f){
   char path[256];snprintf(path,sizeof path,MUSIC_DISC_DIR "/%02d.pcm",current+1);
   f=fopen(path,"rb");
   if(!f){LOCK();if(revision==seen){disc_state=0;music_ring_reset(&ring);}UNLOCK(); 
    /* No disc (ELF) or invalid disc. Wait for explicit retry. */
    do {thd_sleep(100);LOCK();live=running;rev=revision;UNLOCK();}while(live&&rev==seen);
    continue;
   }
  }
  if(free_bytes<sizeof disc_chunk){thd_sleep(10);continue;}
  size_t n=fread(disc_chunk,1,sizeof disc_chunk,f);
  if(n%4||ferror(f)){
   fclose(f);f=NULL;LOCK();if(revision==seen){disc_state=0;music_ring_reset(&ring);}UNLOCK();
   do{thd_sleep(100);LOCK();live=running;rev=revision;UNLOCK();}while(live&&rev==seen);
   continue;
  }
  LOCK();
  if(revision==seen){
   music_ring_write(&ring,disc_chunk,n);
   if(ring.used>=96*1024||(!n&&ring.used)){disc_state=2;filled=1;}
   if(filled)track=current;
  }
  UNLOCK();
  if(n==0){fclose(f);f=NULL;current=(current+1)%TRACKS; /* append next track, retain tail */}
 }
 if(f)fclose(f);
 return NULL;
}
#endif
static void poll_stream(void){
 if(music!=SND_STREAM_INVALID&&snd_stream_poll(music)<0){
  snd_stream_stop(music);snd_stream_start(music,MUSIC_RATE,1);
  LOCK();int v=music_level;UNLOCK();snd_stream_volume(music,v*255/100);
 }
}
#ifndef DREAMLATRO_HOST_TEST
static void *player(void *unused){
 (void)unused;int last_volume=-1;
 for(;;){
  LOCK();int live=running,v=music_level;UNLOCK();if(!live)break;
  if(music!=SND_STREAM_INVALID&&v!=last_volume){snd_stream_volume(music,v*255/100);last_volume=v;}
  for(int i=0;i<16;i++){
   LOCK();if(!event_count){UNLOCK();break;}Event e=events[event_read];event_read=(event_read+1)%64;event_count--;UNLOCK();
   snd_sfx_play(handles[e.effect],e.volume,e.pan);
  }
  poll_stream();thd_sleep(5);
 }
 return NULL;
}
#endif
void audio_init(void){
 if(initialized)return;
 if(snd_init()<0){puts("Audio: AICA unavailable");return;}
 initialized=1;running=1;music_pos=0;disc_state=0;track=requested=0;revision=0;underruns=0;music_ring_reset(&ring);
 for(int i=0;i<SFX_COUNT;i++)handles[i]=snd_sfx_load_raw_buf((char*)juice_sfx_pcm+audio_regions[i][0],audio_regions[i][1],AUDIO_RATE,16,1);
 if(snd_stream_init()>=0){
  stream_initialized=1;music=snd_stream_alloc(music_callback,32768);
  if(music!=SND_STREAM_INVALID){snd_stream_start(music,MUSIC_RATE,1);snd_stream_volume(music,music_level*255/100);}
 }
#ifndef DREAMLATRO_HOST_TEST
 event_read=event_write=event_count=0;
 player_thread=thd_create(0,player,NULL);
 if(player_thread&&music!=SND_STREAM_INVALID)reader_thread=thd_create(0,reader,NULL);
 if(!player_thread)puts("Audio: thread unavailable, using frame polling");
#endif
}
void audio_poll(void){
#ifndef DREAMLATRO_HOST_TEST
 if(player_thread)return;
#endif
 poll_stream();
}
void audio_shutdown(void){
 if(!initialized)return;
 LOCK();running=0;UNLOCK();
#ifndef DREAMLATRO_HOST_TEST
 if(reader_thread){thd_join(reader_thread,NULL);reader_thread=NULL;}
 if(player_thread){thd_join(player_thread,NULL);player_thread=NULL;}
#endif
 if(music!=SND_STREAM_INVALID){snd_stream_stop(music);snd_stream_destroy(music);music=SND_STREAM_INVALID;}
 if(stream_initialized){snd_stream_shutdown();stream_initialized=0;}
 snd_sfx_stop_all();
 for(int i=0;i<SFX_COUNT;i++)if(handles[i]!=SFXHND_INVALID){snd_sfx_unload(handles[i]);handles[i]=SFXHND_INVALID;}
 snd_shutdown();initialized=0;
}
void audio_play(SoundEffect s,int pan){
 if(!initialized||s<0||s>=SFX_COUNT||!sfx_level||handles[s]==SFXHND_INVALID)return;
 if(pan<0)pan=0;
 if(pan>255)pan=255;
#ifndef DREAMLATRO_HOST_TEST
 if(player_thread){LOCK();if(event_count<64){events[event_write]=(Event){s,sfx_level*255/100,pan};event_write=(event_write+1)%64;event_count++;}UNLOCK();return;}
#endif
 snd_sfx_play(handles[s],sfx_level*255/100,pan);
}
int audio_music_level(void){LOCK();int v=music_level;UNLOCK();return v;}
int audio_sfx_level(void){return sfx_level;}
int audio_option_cursor(void){return option_cursor;}
void audio_option_move(int delta){if(delta){option_cursor=(option_cursor+delta+3)%3;audio_play(SFX_MOVE,128);}}
void audio_option_adjust(int delta){
 if(option_cursor==2){theme=(theme+delta+3)%3;audio_play(SFX_SELECT,128);return;}
 int m=audio_music_level(),s=sfx_level;if(option_cursor)s+=delta*10;else m+=delta*10;audio_set_levels(m,s);audio_play(SFX_SELECT,128);
}
void audio_set_levels(int m,int s){
 LOCK();music_level=m<0?0:m>100?100:m;sfx_level=s<0?0:s>100?100:s;UNLOCK();
#ifndef DREAMLATRO_HOST_TEST
 if(player_thread)return;
#endif
 if(music!=SND_STREAM_INVALID)snd_stream_volume(music,music_level*255/100);
}
void audio_set_theme(int t){theme=t>=0&&t<3?t:0;}
int audio_theme(void){return theme;}
void audio_track_change(int delta){
 LOCK();requested=(track+delta+TRACKS)%TRACKS;track=requested;revision++;music_ring_reset(&ring);if(disc_state)disc_state=1;UNLOCK();
}
int audio_disc_state(void){LOCK();int s=disc_state;UNLOCK();return s;}
int audio_track_index(void){LOCK();int i=track;UNLOCK();return i;}
const char *audio_track_name(void){return audio_disc_state()?names[audio_track_index()]:"AMERICANO / DEBUG LOOP";}
unsigned audio_underruns(void){LOCK();unsigned n=underruns;UNLOCK();return n;}
