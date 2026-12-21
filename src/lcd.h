#ifndef DL_LCD_H
#define DL_LCD_H
#include "game.h"
void lcd_render(const Game *g,int paused,const char *status,uint8_t out[192]);
#endif
