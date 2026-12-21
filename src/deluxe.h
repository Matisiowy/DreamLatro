#ifndef DL_DELUXE_H
#define DL_DELUXE_H
#include "game.h"
extern int deluxe_panel,deluxe_cursor,deluxe_speed,deluxe_shake;
void deluxe_open(void);
void deluxe_cycle(int delta);
void deluxe_move(const Game *g,int delta);
void deluxe_action(Game *g);
void deluxe_alt(Game *g);
void deluxe_update(Game *g);
int deluxe_remaining(const Game *g,int suit,int rank);
#endif
