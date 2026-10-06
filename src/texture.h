#ifndef DREAMLATRO_TEXTURE_H
#define DREAMLATRO_TEXTURE_H

#include <dc/pvr.h>

int texture_init(void);
void texture_shutdown(void);

int texture_jokers_ready(void);
int texture_cards_ready(void);

void texture_draw_card(
    int card_id,
    float x,
    float y,
    float w,
    float h,
    float z
);

void texture_draw_translucent_rect(
    float x,
    float y,
    float w,
    float h,
    float z,
    unsigned int color
);

void texture_draw_glow_frame(
    float x,
    float y,
    float w,
    float h,
    float z,
    unsigned int color
);

void texture_draw_joker(
    int joker_id,
    float x,
    float y,
    float w,
    float h,
    float z
);

#endif
