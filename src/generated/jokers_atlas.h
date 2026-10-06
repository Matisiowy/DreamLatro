#ifndef DREAMLATRO_JOKERS_ATLAS_H
#define DREAMLATRO_JOKERS_ATLAS_H

#include <stdint.h>

#define JOKER_ATLAS_W 512
#define JOKER_ATLAS_H 512

#define JOKER_SPRITE_W 64
#define JOKER_SPRITE_H 96

typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t w;
    uint16_t h;
} JokerSpriteRect;

static const JokerSpriteRect g_joker_sprite_rects[18] = {
    /* 00 classic */ { 8, 8, 64, 96 },
    /* 01 moon */ { 80, 8, 64, 96 },
    /* 02 banana */ { 152, 8, 64, 96 },
    /* 03 dice */ { 224, 8, 64, 96 },
    /* 04 cat */ { 296, 8, 64, 96 },
    /* 05 glitch */ { 368, 8, 64, 96 },
    /* 06 fire */ { 8, 112, 64, 96 },
    /* 07 clock */ { 80, 112, 64, 96 },
    /* 08 wireframe */ { 152, 112, 64, 96 },
    /* 09 money */ { 224, 112, 64, 96 },
    /* 10 galaxy */ { 296, 112, 64, 96 },
    /* 11 balance */ { 368, 112, 64, 96 },
    /* 12 handshake */ { 8, 216, 64, 96 },
    /* 13 eye */ { 80, 216, 64, 96 },
    /* 14 smile */ { 152, 216, 64, 96 },
    /* 15 clover */ { 224, 216, 64, 96 },
    /* 16 bomb */ { 296, 216, 64, 96 },
    /* 17 crystal */ { 368, 216, 64, 96 },
};

typedef struct {
    float u0;
    float v0;
    float u1;
    float v1;
} JokerSpriteUV;

static const JokerSpriteUV g_joker_sprite_uv[18] = {
    /* 00 classic */ { 0.015625f, 0.015625f, 0.140625f, 0.203125f },
    /* 01 moon */ { 0.156250f, 0.015625f, 0.281250f, 0.203125f },
    /* 02 banana */ { 0.296875f, 0.015625f, 0.421875f, 0.203125f },
    /* 03 dice */ { 0.437500f, 0.015625f, 0.562500f, 0.203125f },
    /* 04 cat */ { 0.578125f, 0.015625f, 0.703125f, 0.203125f },
    /* 05 glitch */ { 0.718750f, 0.015625f, 0.843750f, 0.203125f },
    /* 06 fire */ { 0.015625f, 0.218750f, 0.140625f, 0.406250f },
    /* 07 clock */ { 0.156250f, 0.218750f, 0.281250f, 0.406250f },
    /* 08 wireframe */ { 0.296875f, 0.218750f, 0.421875f, 0.406250f },
    /* 09 money */ { 0.437500f, 0.218750f, 0.562500f, 0.406250f },
    /* 10 galaxy */ { 0.578125f, 0.218750f, 0.703125f, 0.406250f },
    /* 11 balance */ { 0.718750f, 0.218750f, 0.843750f, 0.406250f },
    /* 12 handshake */ { 0.015625f, 0.421875f, 0.140625f, 0.609375f },
    /* 13 eye */ { 0.156250f, 0.421875f, 0.281250f, 0.609375f },
    /* 14 smile */ { 0.296875f, 0.421875f, 0.421875f, 0.609375f },
    /* 15 clover */ { 0.437500f, 0.421875f, 0.562500f, 0.609375f },
    /* 16 bomb */ { 0.578125f, 0.421875f, 0.703125f, 0.609375f },
    /* 17 crystal */ { 0.718750f, 0.421875f, 0.843750f, 0.609375f },
};

#endif
