#include "renderer.h"

#include <dc/pvr.h>
#include <stdint.h>

typedef struct {
    char c;
    uint8_t rows[5];
} Glyph;

static const Glyph glyphs[] = {
    {'0',{7,5,5,5,7}},
    {'1',{2,6,2,2,7}},
    {'2',{7,1,7,4,7}},
    {'3',{7,1,7,1,7}},
    {'4',{5,5,7,1,1}},
    {'5',{7,4,7,1,7}},
    {'6',{7,4,7,5,7}},
    {'7',{7,1,1,1,1}},
    {'8',{7,5,7,5,7}},
    {'9',{7,5,7,1,7}},

    {'A',{2,5,7,5,5}},
    {'B',{6,5,6,5,6}},
    {'C',{3,4,4,4,3}},
    {'D',{6,5,5,5,6}},
    {'E',{7,4,6,4,7}},
    {'F',{7,4,6,4,4}},
    {'G',{3,4,5,5,3}},
    {'H',{5,5,7,5,5}},
    {'I',{7,2,2,2,7}},
    {'J',{1,1,1,5,2}},
    {'K',{5,5,6,5,5}},
    {'L',{4,4,4,4,7}},
    {'M',{5,7,7,5,5}},
    {'N',{5,7,7,7,5}},
    {'O',{2,5,5,5,2}},
    {'P',{6,5,6,4,4}},
    {'Q',{2,5,5,7,3}},
    {'R',{6,5,6,5,5}},
    {'S',{3,4,2,1,6}},
    {'T',{7,2,2,2,2}},
    {'U',{5,5,5,5,7}},
    {'V',{5,5,5,5,2}},
    {'W',{5,5,7,7,5}},
    {'X',{5,5,2,5,5}},
    {'Y',{5,5,2,2,2}},
    {'Z',{7,1,2,4,7}},

    {'-',{0,0,7,0,0}},
    {'/',{1,1,2,4,4}},
    {'=',{0,7,0,7,0}},
    {'$',{3,6,3,3,6}},
    {' ',{0,0,0,0,0}}
};

static void draw_rect(
    float x,
    float y,
    float w,
    float h,
    float z,
    uint32_t color
) {
    pvr_vertex_t v;

    v.flags = PVR_CMD_VERTEX;

    v.x = x;
    v.y = y;
    v.z = z;

    v.u = 0;
    v.v = 0;

    v.argb = color;
    v.oargb = 0;

    pvr_prim(&v, sizeof(v));

    v.x = x + w;
    v.y = y;

    pvr_prim(&v, sizeof(v));

    v.x = x;
    v.y = y + h;

    pvr_prim(&v, sizeof(v));

    v.flags = PVR_CMD_VERTEX_EOL;

    v.x = x + w;
    v.y = y + h;

    pvr_prim(&v, sizeof(v));
}

static const uint8_t *find_glyph(char c) {
    unsigned int count =
        sizeof(glyphs) /
        sizeof(glyphs[0]);

    for(unsigned int i = 0; i < count; i++) {
        if(glyphs[i].c == c)
            return glyphs[i].rows;
    }

    return glyphs[count - 1].rows;
}

static void draw_char(
    float x,
    float y,
    char c,
    float scale,
    float z,
    uint32_t color
) {
    const uint8_t *rows =
        find_glyph(c);

    for(int yy = 0; yy < 5; yy++) {
        for(int xx = 0; xx < 3; xx++) {
            if(rows[yy] &
               (1 << (2 - xx))) {

                draw_rect(
                    x + xx * scale,
                    y + yy * scale,
                    scale,
                    scale,
                    z,
                    color
                );
            }
        }
    }
}

static void draw_text(
    float x,
    float y,
    const char *text,
    float scale,
    float z,
    uint32_t color
) {
    while(*text) {
        draw_char(
            x,
            y,
            *text,
            scale,
            z,
            color
        );

        x += scale * 4.0f;
        text++;
    }
}

static void int_to_string(
    int value,
    char *out
) {
    char temp[16];

    int i = 0;
    int j;

    if(value == 0) {
        out[0] = '0';
        out[1] = 0;
        return;
    }

    if(value < 0) {
        *out++ = '-';
        value = -value;
    }

    while(value > 0) {
        temp[i++] =
            '0' + (value % 10);

        value /= 10;
    }

    for(j = 0; j < i; j++)
        out[j] = temp[i - j - 1];

    out[i] = 0;
}

static void rank_string(
    int rank,
    char *out
) {
    if(rank >= 2 && rank <= 9) {
        out[0] = '0' + rank;
        out[1] = 0;
    }
    else if(rank == 10) {
        out[0] = '1';
        out[1] = '0';
        out[2] = 0;
    }
    else if(rank == 11) {
        out[0] = 'J';
        out[1] = 0;
    }
    else if(rank == 12) {
        out[0] = 'Q';
        out[1] = 0;
    }
    else if(rank == 13) {
        out[0] = 'K';
        out[1] = 0;
    }
    else {
        out[0] = 'A';
        out[1] = 0;
    }
}

static void draw_suit(
    float x,
    float y,
    Suit suit,
    float scale,
    float z
) {
    uint32_t color =
        (suit == SUIT_HEARTS ||
         suit == SUIT_DIAMONDS)
        ? 0xffdc3434
        : 0xff202020;

    static const uint8_t heart[5] = {
        0x0a,
        0x1f,
        0x1f,
        0x0e,
        0x04
    };

    static const uint8_t diamond[5] = {
        0x04,
        0x0e,
        0x1f,
        0x0e,
        0x04
    };

    static const uint8_t club[5] = {
        0x04,
        0x0e,
        0x15,
        0x0e,
        0x04
    };

    static const uint8_t spade[5] = {
        0x04,
        0x0e,
        0x1f,
        0x15,
        0x04
    };

    const uint8_t *bitmap;

    switch(suit) {
        case SUIT_HEARTS:
            bitmap = heart;
            break;

        case SUIT_DIAMONDS:
            bitmap = diamond;
            break;

        case SUIT_CLUBS:
            bitmap = club;
            break;

        case SUIT_SPADES:
        default:
            bitmap = spade;
            break;
    }

    for(int yy = 0; yy < 5; yy++) {
        for(int xx = 0; xx < 5; xx++) {
            if(bitmap[yy] &
               (1 << (4 - xx))) {

                draw_rect(
                    x + xx * scale,
                    y + yy * scale,
                    scale,
                    scale,
                    z,
                    color
                );
            }
        }
    }
}

static void render_jokers(
    const Game *game
) {
    const float card_w = 94.0f;
    const float card_h = 58.0f;
    const float spacing = 8.0f;

    const float total =
        MAX_JOKERS * card_w +
        (MAX_JOKERS - 1) * spacing;

    const float start_x =
        (640.0f - total) / 2.0f;

    draw_text(
        28,
        225,
        "JOKERS",
        2,
        4,
        0xffb8a7ff
    );

    for(int i = 0; i < MAX_JOKERS; i++) {
        float x =
            start_x +
            i * (card_w + spacing);

        float y = 245.0f;

        JokerType type =
            game->jokers.slots[i].type;

        uint32_t body_color =
            (type == JOKER_NONE)
            ? 0xff24332e
            : 0xff4c386b;

        if(game->jokers.triggered[i]) {
            body_color =
                0xff7550a8;
        }

        if(game->scoring.phase == SCORE_JOKER &&
           game->scoring.active_joker == i) {
            body_color =
                0xffa66cff;

            y -= 10.0f;
        }

        draw_rect(
            x + 3,
            y + 4,
            card_w,
            card_h,
            2.0f,
            0x55000000
        );

        draw_rect(
            x,
            y,
            card_w,
            card_h,
            3.0f,
            body_color
        );

        if(type == JOKER_NONE) {
            draw_text(
                x + 17,
                y + 23,
                "EMPTY",
                2,
                4,
                0xff718078
            );

            continue;
        }

        draw_text(
            x + 7,
            y + 8,
            joker_name(type),
            2,
            4,
            0xffffffff
        );

        draw_text(
            x + 7,
            y + 35,
            joker_short_effect(type),
            1,
            4,
            0xffe5d6ff
        );
    }
}

static void render_shop(
    const Game *game
) {
    char buf[32];

    draw_text(
        28, 25,
        "DREAMLATRO SHOP",
        4, 4,
        0xffffffff
    );

    draw_text(
        28, 65,
        "MONEY",
        3, 4,
        0xff55d98b
    );

    draw_text(
        115, 65,
        "$",
        3, 4,
        0xffffd65a
    );

    int_to_string(
        game->money,
        buf
    );

    draw_text(
        135, 65,
        buf,
        3, 4,
        0xffffffff
    );

    draw_text(
        350, 65,
        "REWARD",
        2, 4,
        0xff82978d
    );

    draw_text(
        445, 65,
        "+$",
        2, 4,
        0xff55d98b
    );

    int_to_string(
        game->last_reward,
        buf
    );

    draw_text(
        475, 65,
        buf,
        2, 4,
        0xffffffff
    );

    draw_text(
        28, 112,
        "BUY A JOKER",
        3, 4,
        0xffb8a7ff
    );

    const float offer_w = 170.0f;
    const float offer_h = 150.0f;
    const float gap = 20.0f;

    const float total =
        SHOP_SIZE * offer_w +
        (SHOP_SIZE - 1) * gap;

    const float start_x =
        (640.0f - total) / 2.0f;

    for(int i = 0; i < SHOP_SIZE; i++) {
        float x =
            start_x +
            i * (offer_w + gap);

        float y = 155.0f;

        const ShopOffer *offer =
            &game->shop.offers[i];

        uint32_t body =
            offer->sold
            ? 0xff28332f
            : 0xff4c386b;

        if(i == game->shop.cursor) {
            draw_rect(
                x - 5,
                y - 5,
                offer_w + 10,
                offer_h + 10,
                2.5f,
                0xffffcc00
            );
        }

        draw_rect(
            x,
            y,
            offer_w,
            offer_h,
            3.0f,
            body
        );

        if(offer->sold) {
            draw_text(
                x + 48,
                y + 65,
                "SOLD",
                4, 4,
                0xff718078
            );

            continue;
        }

        draw_text(
            x + 12,
            y + 18,
            joker_name(
                offer->joker
            ),
            3, 4,
            0xffffffff
        );

        draw_text(
            x + 12,
            y + 58,
            joker_short_effect(
                offer->joker
            ),
            2, 4,
            0xffe5d6ff
        );

        draw_text(
            x + 12,
            y + 108,
            "$",
            3, 4,
            0xffffd65a
        );

        int_to_string(
            offer->price,
            buf
        );

        draw_text(
            x + 32,
            y + 108,
            buf,
            3, 4,
            0xffffffff
        );
    }

    draw_text(
        28, 350,
        "YOUR JOKERS",
        2, 4,
        0xffb8a7ff
    );

    for(int i = 0; i < MAX_JOKERS; i++) {
        float x =
            28.0f +
            i * 118.0f;

        float y = 375.0f;

        JokerType type =
            game->jokers.slots[i].type;

        draw_rect(
            x,
            y,
            105,
            38,
            3,
            type == JOKER_NONE
                ? 0xff24332e
                : 0xff4c386b
        );

        draw_text(
            x + 7,
            y + 13,
            type == JOKER_NONE
                ? "EMPTY"
                : joker_name(type),
            1,
            4,
            type == JOKER_NONE
                ? 0xff718078
                : 0xffffffff
        );
    }

    draw_text(
        28, 445,
        "A BUY",
        2, 4,
        0xffffffff
    );

    draw_text(
        190, 445,
        "X REROLL $1",
        2, 4,
        0xffffffff
    );

    draw_text(
        440, 445,
        "START NEXT",
        2, 4,
        0xffffffff
    );
}

static void render_cards(
    const Game *game
) {
    const float card_w = 62.0f;
    const float card_h = 90.0f;
    const float spacing = 7.0f;

    const float total =
        HAND_SIZE * card_w +
        (HAND_SIZE - 1) * spacing;

    const float start_x =
        (640.0f - total) / 2.0f;

    for(int i = 0; i < HAND_SIZE; i++) {
        float x =
            start_x +
            i * (card_w + spacing);

        float y = 320.0f;

        const Card *card =
            &game->hand[i];

        if(game->scoring.phase != SCORE_IDLE)
            card =
                &game->scoring.played_hand[i];

        if(card->selected)
            y -= 18.0f;

        if(game->scoring.phase == SCORE_CARD &&
           game->scoring.active_card == i) {
            y -= 14.0f;
        }

        draw_rect(
            x + 4,
            y + 5,
            card_w,
            card_h,
            2.0f,
            0x66000000
        );

        draw_rect(
            x,
            y,
            card_w,
            card_h,
            3.0f,
            0xfff3f1e9
        );

        uint32_t color =
            (card->suit == SUIT_HEARTS ||
             card->suit == SUIT_DIAMONDS)
            ? 0xffd93636
            : 0xff202020;

        char rank[3];

        rank_string(
            card->rank,
            rank
        );

        draw_text(
            x + 7,
            y + 7,
            rank,
            3.0f,
            4.0f,
            color
        );

        draw_suit(
            x + 19,
            y + 35,
            card->suit,
            5.0f,
            4.0f
        );

        if(i == game->cursor) {
            draw_rect(
                x,
                y + card_h + 8,
                card_w,
                5,
                5.0f,
                0xffffcc00
            );
        }
    }
}

static void render_scoring(
    const Game *game
) {
    if(game->scoring.phase == SCORE_IDLE)
        return;

    char buf[32];

    /*
       Dark scoring panel.
    */
    draw_rect(
        345, 105,
        265, 105,
        3.0f,
        0xdd10251f
    );

    draw_text(
        360, 117,
        poker_hand_name(
            game->scoring.final_result.hand
        ),
        2,
        5,
        0xffffd65a
    );

    int_to_string(
        game->scoring.display_chips,
        buf
    );

    draw_text(
        360, 150,
        buf,
        4,
        5,
        0xff8ab6ff
    );

    draw_text(
        425, 150,
        "X",
        4,
        5,
        0xffffffff
    );

    int_to_string(
        game->scoring.display_mult,
        buf
    );

    draw_text(
        455, 150,
        buf,
        4,
        5,
        0xffff6c6c
    );

    if(game->scoring.phase == SCORE_TOTAL ||
       game->scoring.phase == SCORE_FINISHED) {

        draw_text(
            500, 150,
            "=",
            4,
            5,
            0xffffffff
        );

        int_to_string(
            game->scoring.display_gain,
            buf
        );

        draw_text(
            530, 150,
            buf,
            4,
            5,
            0xffffd65a
        );
    }

    if(game->scoring.phase == SCORE_CARD &&
       game->scoring.active_card >= 0) {

        int index =
            game->scoring.active_card;

        draw_text(
            360, 185,
            "CARD +",
            2,
            5,
            0xff8ab6ff
        );

        int_to_string(
            game->scoring.card_chip_value[index],
            buf
        );

        draw_text(
            445, 185,
            buf,
            2,
            5,
            0xffffffff
        );
    }

    if(game->scoring.phase == SCORE_JOKER &&
       game->scoring.active_joker >= 0) {

        int index =
            game->scoring.active_joker;

        draw_text(
            360, 185,
            joker_name(
                game->jokers.slots[index].type
            ),
            2,
            5,
            0xffd3b5ff
        );

        if(game->jokers.mult_added[index]) {
            draw_text(
                470, 185,
                "+MULT",
                1,
                5,
                0xffff6c6c
            );
        }
        else if(game->jokers.chips_added[index]) {
            draw_text(
                470, 185,
                "+CHIPS",
                1,
                5,
                0xff8ab6ff
            );
        }
    }
}

static void render_hud(
    const Game *game
) {
    char buf[32];

    draw_text(
        28, 28,
        "DREAMLATRO",
        4, 4,
        0xffffffff
    );

    draw_text(
        28, 57,
        "SMALL BLIND",
        3, 4,
        0xff9bc7b1
    );

    draw_text(
        230, 57,
        "BLIND",
        2, 4,
        0xff82978d
    );

    int_to_string(
        game->blind_number,
        buf
    );

    draw_text(
        300, 57,
        buf,
        2, 4,
        0xffffffff
    );

    int_to_string(
        game->score,
        buf
    );

    draw_text(
        420, 28,
        buf,
        4, 4,
        0xffffffff
    );

    draw_text(
        470, 28,
        "/",
        4, 4,
        0xff82978d
    );

    int_to_string(
        game->blind_target,
        buf
    );

    draw_text(
        490, 28,
        buf,
        4, 4,
        0xffffffff
    );

    draw_text(
        28, 105,
        "HANDS",
        3, 4,
        0xff8ab6ff
    );

    int_to_string(
        game->hands_left,
        buf
    );

    draw_text(
        105, 105,
        buf,
        3, 4,
        0xffffffff
    );

    draw_text(
        155, 105,
        "DISCARDS",
        3, 4,
        0xffff8a8a
    );

    int_to_string(
        game->discards_left,
        buf
    );

    draw_text(
        270, 105,
        buf,
        3, 4,
        0xffffffff
    );

    if(game->last_result.hand != HAND_NONE &&
       game->scoring.phase == SCORE_IDLE) {
        draw_text(
            28, 155,
            poker_hand_name(
                game->last_result.hand
            ),
            4, 4,
            0xffffd65a
        );

        int_to_string(
            game->last_result.chips,
            buf
        );

        draw_text(
            28, 185,
            buf,
            4, 4,
            0xff8ab6ff
        );

        draw_text(
            90, 185,
            "X",
            4, 4,
            0xffffffff
        );

        int_to_string(
            game->last_result.mult,
            buf
        );

        draw_text(
            115, 185,
            buf,
            4, 4,
            0xffff6c6c
        );

        draw_text(
            155, 185,
            "=",
            4, 4,
            0xffffffff
        );

        int_to_string(
            game->last_result.gain,
            buf
        );

        draw_text(
            185, 185,
            buf,
            4, 4,
            0xffffd65a
        );
    }

    if(game->round_state == ROUND_PLAYING &&
       game->scoring.phase == SCORE_IDLE) {
        draw_text(
            28, 450,
            "A SELECT",
            2, 4,
            0xffffffff
        );

        draw_text(
            220, 450,
            "X DISCARD",
            2, 4,
            0xffffffff
        );

        draw_text(
            435, 450,
            "START PLAY",
            2, 4,
            0xffffffff
        );
    }
    else if(
        game->round_state ==
        ROUND_CLEARED
    ) {
        draw_rect(
            105, 395,
            430, 58,
            6.0f,
            0xee17362c
        );

        draw_text(
            160, 407,
            "BLIND CLEARED",
            4, 7,
            0xff55d98b
        );

        draw_text(
            218, 435,
            "START NEXT",
            2, 7,
            0xffffffff
        );
    }
    else if(
        game->round_state ==
        ROUND_FAILED
    ) {
        draw_rect(
            105, 395,
            430, 58,
            6.0f,
            0xee321b1b
        );

        draw_text(
            175, 407,
            "BLIND FAILED",
            4, 7,
            0xffff6c6c
        );

        draw_text(
            210, 435,
            "START NEW RUN",
            2, 7,
            0xffffffff
        );
    }
}

void renderer_init(void) {
    pvr_init_defaults();
}

void renderer_draw(
    const Game *game
) {
    pvr_wait_ready();

    pvr_scene_begin();
    pvr_list_begin(PVR_LIST_OP_POLY);

    pvr_poly_cxt_t cxt;
    pvr_poly_hdr_t hdr;

    pvr_poly_cxt_col(
        &cxt,
        PVR_LIST_OP_POLY
    );

    pvr_poly_compile(
        &hdr,
        &cxt
    );

    pvr_prim(
        &hdr,
        sizeof(hdr)
    );

    draw_rect(
        0, 0,
        640, 480,
        0.1f,
        0xff0d251d
    );

    draw_rect(
        18, 18,
        604, 75,
        1.0f,
        0xff17362c
    );

    draw_rect(
        28, 78,
        570, 8,
        2.0f,
        0xff29453b
    );

    float progress =
        (float)game->score /
        (float)game->blind_target;

    if(progress > 1.0f)
        progress = 1.0f;

    if(progress < 0.0f)
        progress = 0.0f;

    draw_rect(
        28, 78,
        570.0f * progress,
        8,
        3.0f,
        0xff55b77b
    );

    if(game->screen == SCREEN_SHOP) {
        render_shop(game);
    }
    else {
        render_hud(game);
        render_jokers(game);
        render_cards(game);
        render_scoring(game);
    }

    pvr_list_finish();
    pvr_scene_finish();
}
