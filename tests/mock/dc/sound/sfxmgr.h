#pragma once
#include <stddef.h>
#include <stdint.h>
typedef uint32_t sfxhnd_t;
#define SFXHND_INVALID 0
sfxhnd_t snd_sfx_load_raw_buf(char*,size_t,uint32_t,uint16_t,uint16_t);
int snd_sfx_play(sfxhnd_t,int,int);
void snd_sfx_stop_all(void);
void snd_sfx_unload(sfxhnd_t);
