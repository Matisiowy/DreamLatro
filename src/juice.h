#ifndef DREAMLATRO_JUICE_H
#define DREAMLATRO_JUICE_H
#include "game.h"
void juice_update(const Game *g);
void juice_draw(void);
float juice_card_x(int slot);
float juice_card_y(int slot);
int juice_round_score(void);
float juice_pulse(void);
float juice_shake(void);
float juice_bg_x(void);
float juice_bg_y(void);
#endif
