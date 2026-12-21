#ifndef DL_PROFILE_H
#define DL_PROFILE_H
#include "game.h"
typedef struct {uint32_t magic,version,generation;uint32_t seen[2];uint32_t runs,wins,losses,best_ante,best_hand,total_hands,last_finished,last_win,trace_record;int music,sfx,theme;uint32_t crc;} Profile;
const Profile *profile_get(void);
void profile_init(void);
void profile_tick(const Game *g);
void profile_settings(void);
int profile_seen(JokerType t);
int profile_count(void);
int profile_flush(void);
#endif
