#ifndef DREAMLATRO_TEXTURE_H
#define DREAMLATRO_TEXTURE_H
#include <stdint.h>
#include "generated/rework_ui.h"

int texture_init(void);
void texture_shutdown(void);
int texture_load_menu(void);
int texture_load_game(void);
int texture_menu_ready(void);
int texture_cards_ready(void);
int texture_jokers_ready(void);
void sprite_begin(void);
void sprite_flush(void);
void texture_draw_card_rotated(int id,float x,float y,float w,float h,float z,float angle,uint32_t color);
void texture_draw_joker_rotated(int id,float x,float y,float w,float h,float z,float angle);
void texture_draw_card_tinted(int id,float x,float y,float w,float h,float z,uint32_t color);
void ui_background_scroll(float dx,float dy,uint32_t color);
void texture_draw_card(int id,float x,float y,float w,float h,float z);
void texture_draw_joker(int id,float x,float y,float w,float h,float z);
void texture_draw_menu_sprite(int id,float x,float y,float w,float h,float z);
void ui_sprite(UiSprite id,float x,float y,float w,float h,float z,uint32_t color);
void ui_panel(UiSprite id,float x,float y,float w,float h,float z);
void ui_text(float x,float y,const char *s,float height,float z,uint32_t color);
float ui_text_width(const char *s,float height);
void texture_backdrop(float phase,uint32_t color);
#endif
