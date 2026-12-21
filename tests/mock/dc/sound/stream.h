#pragma once
#include <stdint.h>
typedef int snd_stream_hnd_t;
typedef void *(*snd_stream_callback_t)(snd_stream_hnd_t,int,int*);
#define SND_STREAM_INVALID (-1)
int snd_stream_init(void);
void snd_stream_shutdown(void);
snd_stream_hnd_t snd_stream_alloc(snd_stream_callback_t,int);
void snd_stream_start(snd_stream_hnd_t,uint32_t,int);
void snd_stream_stop(snd_stream_hnd_t);
void snd_stream_destroy(snd_stream_hnd_t);
int snd_stream_poll(snd_stream_hnd_t);
void snd_stream_volume(snd_stream_hnd_t,int);
