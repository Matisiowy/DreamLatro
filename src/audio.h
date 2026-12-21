#ifndef DREAMLATRO_AUDIO_H
#define DREAMLATRO_AUDIO_H
#include "generated/audio_bank.h"
void audio_set_theme(int theme);
int audio_theme(void);
void audio_set_levels(int music,int sfx);
void audio_init(void);
void audio_shutdown(void);
void audio_poll(void);
void audio_play(SoundEffect s,int pan);
int audio_music_level(void);
int audio_sfx_level(void);
int audio_option_cursor(void);
void audio_option_move(int delta);
void audio_option_adjust(int delta);
void audio_track_change(int delta);
int audio_disc_state(void);
int audio_track_index(void);
const char *audio_track_name(void);
unsigned audio_underruns(void);
#endif
