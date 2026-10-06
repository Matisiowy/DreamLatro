#include "renderer.h"
#include "texture.h"
#include "generated/menu_atlas_v2.h"

#include <dc/pvr.h>
#include <stdint.h>
#include <string.h>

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
    {'>',{4,2,1,2,4}},
    {'<',{1,2,4,2,1}},
    {'/',{1,1,2,4,4}},
    {'=',{0,7,0,7,0}},
    {'$',{3,6,3,3,6}},
    {' ',{0,0,0,0,0}}
};

static int anim_abs(int value) {
    return value < 0 ? -value : value;
}

/*
   Cheap triangle-wave bounce.

   frame:
   0  -> 0
   4  -> maximum lift
   8  -> 0

   Afterwards it stays at zero.
*/
static float anim_bounce(
    int frame,
    float height
) {
    if(frame < 0 || frame >= 9)
        return 0.0f;

    int distance =
        anim_abs(4 - frame);

    return height *
        (1.0f - (float)distance / 4.0f);
}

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
    const float card_w = 64.0f;
    const float card_h = 72.0f;
    const float spacing = 12.0f;

    const float total =
        MAX_JOKERS * card_w +
        (MAX_JOKERS - 1) * spacing;

    const float start_x =
        205.0f +
        (415.0f - total) / 2.0f;

    draw_text(
        205,
        18,
        "JOKERS",
        2,
        4,
        0xffb8a7ff
    );

    for(int i = 0; i < MAX_JOKERS; i++) {
        float x =
            start_x +
            i * (card_w + spacing);

        float y = 42.0f;

        JokerType type =
            game->jokers.slots[i].type;

        if(
            game->scoring.phase == SCORE_JOKER &&
            game->scoring.active_joker == i
        ) {
            y -= anim_bounce(
                game->scoring.phase_frame,
                10.0f
            );
        }

        /*
         * Empty slot: only a subtle outline.
         * Occupied slots are filled by the texture pass.
         */
        if(type == JOKER_NONE) {
            draw_rect(
                x,
                y,
                card_w,
                card_h,
                2.0f,
                0xff1b3029
            );

            draw_rect(
                x + 2,
                y + 2,
                card_w - 4,
                card_h - 4,
                3.0f,
                0xff0d251d
            );

            draw_text(
                x + 14,
                y + 32,
                "EMPTY",
                1,
                4,
                0xff52675e
            );
        }
        else if(game->jokers.triggered[i]) {
            /*
             * Tiny glow behind a triggered Joker.
             */
            draw_rect(
                x - 3,
                y - 3,
                card_w + 6,
                card_h + 6,
                2.0f,
                0xff7550a8
            );
        }
    }
}

static void render_shop(
    const Game *game
) {
    char buf[32];

    /*
     * ========================================================
     * BACKGROUND
     * ========================================================
     */

    draw_rect(
        0, 0,
        640, 480,
        0.5f,
        0xff071b16
    );

    /*
     * ========================================================
     * LEFT CONTROL DECK
     * ========================================================
     */

    draw_rect(
        0, 0,
        194, 480,
        1.0f,
        0xff0b211b
    );

    /*
     * SHOP marquee.
     */
    draw_rect(
        10, 12,
        174, 82,
        2,
        0xff3b3210
    );

    draw_rect(
        12, 14,
        170, 78,
        3,
        0xff493c0d
    );

    draw_text(
        25, 26,
        "SHOP",
        4, 5,
        0xffffd85a
    );

    draw_text(
        25, 70,
        "IMPROVE YOUR RUN",
        1, 5,
        0xfffff0b0
    );

    /*
     * MONEY
     */
    draw_rect(
        10, 108,
        174, 61,
        2,
        0xff12362d
    );

    draw_text(
        22, 120,
        "MONEY",
        2, 4,
        0xff55e6a5
    );

    draw_text(
        22, 145,
        "$",
        3, 4,
        0xffffd65a
    );

    int_to_string(
        game->money,
        buf
    );

    draw_text(
        55, 143,
        buf,
        3, 4,
        0xffffffff
    );

    /*
     * LAST REWARD
     */
    draw_rect(
        10, 179,
        174, 52,
        2,
        0xff102e27
    );

    draw_text(
        22, 190,
        "LAST REWARD",
        1, 4,
        0xff82978d
    );

    draw_text(
        22, 211,
        "$",
        2, 4,
        0xff55e6a5
    );

    int_to_string(
        game->last_reward,
        buf
    );

    draw_text(
        46, 209,
        buf,
        2, 4,
        0xffffffff
    );

    /*
     * NEXT BLIND
     */
    draw_rect(
        10, 241,
        174, 61,
        2,
        0xff492720
    );

    draw_text(
        22, 252,
        "NEXT BLIND",
        2, 4,
        0xffff8f86
    );

    draw_text(
        22, 280,
        "START",
        2, 4,
        0xffffffff
    );

    /*
     * REROLL
     */
    draw_rect(
        10, 312,
        174, 61,
        2,
        0xff123b30
    );

    draw_text(
        22, 323,
        "REROLL",
        2, 4,
        0xff65e6ad
    );

    draw_text(
        22, 350,
        "X",
        2, 4,
        0xffffffff
    );

    draw_text(
        48, 350,
        "$",
        2, 4,
        0xffffd65a
    );

    int_to_string(
        game->shop.reroll_cost,
        buf
    );

    draw_text(
        70, 350,
        buf,
        2, 4,
        0xffffffff
    );

    draw_text(
        22, 408,
        "A BUY",
        2, 4,
        0xffffffff
    );

    draw_text(
        22, 437,
        "DPAD SELECT",
        1, 4,
        0xff42675a
    );

    /*
     * ========================================================
     * RIGHT PLAYFIELD
     * ========================================================
     */

    draw_rect(
        194, 0,
        446, 480,
        1,
        0xff071f19
    );

    /*
     * OWNED JOKERS
     */
    draw_text(
        210, 14,
        "YOUR JOKERS",
        2, 5,
        0xffc5b2ff
    );

    const float owned_w = 64.0f;
    const float owned_h = 68.0f;
    const float owned_gap = 12.0f;

    for(int i = 0; i < MAX_JOKERS; i++) {
        float x =
            210.0f +
            i * (owned_w + owned_gap);

        float y = 37.0f;

        JokerType type =
            game->jokers.slots[i].type;

        /*
         * Thin arcade slot border.
         */
        draw_rect(
            x,
            y,
            owned_w,
            owned_h,
            2,
            type == JOKER_NONE
                ? 0xff174238
                : 0xff285f50
        );

        draw_rect(
            x + 2,
            y + 2,
            owned_w - 4,
            owned_h - 4,
            3,
            0xff09251e
        );

        /*
         * Corner details.
         */
        draw_rect(
            x,
            y,
            9, 2,
            4,
            0xff3d7666
        );

        draw_rect(
            x,
            y,
            2, 9,
            4,
            0xff3d7666
        );

        draw_rect(
            x + owned_w - 9,
            y + owned_h - 2,
            9, 2,
            4,
            0xff3d7666
        );

        draw_rect(
            x + owned_w - 2,
            y + owned_h - 9,
            2, 9,
            4,
            0xff3d7666
        );

        if(type == JOKER_NONE) {
            draw_text(
                x + 14,
                y + 30,
                "EMPTY",
                1, 5,
                0xff315b4e
            );
        }
    }

    /*
     * Market title + decorative line.
     */
    draw_text(
        210, 119,
        "JOKERS FOR SALE",
        2, 5,
        0xffffffff
    );

    draw_rect(
        210, 143,
        410, 2,
        2,
        0xff17694f
    );

    draw_rect(
        210, 141,
        4, 6,
        3,
        0xff38d69b
    );

    draw_rect(
        616, 141,
        4, 6,
        3,
        0xff38d69b
    );

    /*
     * ========================================================
     * MARKET CARDS
     * ========================================================
     */

    const float offer_w = 112.0f;
    const float offer_h = 181.0f;
    const float offer_gap = 20.0f;

    const float total =
        SHOP_SIZE * offer_w +
        (SHOP_SIZE - 1) * offer_gap;

    const float start_x =
        194.0f +
        (446.0f - total) / 2.0f;

    for(int i = 0; i < SHOP_SIZE; i++) {
        const ShopOffer *offer =
            &game->shop.offers[i];

        float x =
            start_x +
            i * (offer_w + offer_gap);

        float y = 158.0f;

        /*
         * Deep extrusion/shadow.
         */
        draw_rect(
            x + 5,
            y + 6,
            offer_w,
            offer_h,
            2,
            0xff020907
        );

        /*
         * Outer frame.
         */
        uint32_t frame_color =
            (i == game->shop.cursor)
            ? 0xffffcf35
            : 0xff195244;

        draw_rect(
            x - 2,
            y - 2,
            offer_w + 4,
            offer_h + 4,
            3,
            frame_color
        );

        /*
         * Inner dark body.
         */
        draw_rect(
            x,
            y,
            offer_w,
            offer_h,
            4,
            offer->sold
                ? 0xff10201b
                : 0xff09251e
        );

        /*
         * Top technical rail.
         */
        draw_rect(
            x + 8,
            y + 5,
            offer_w - 16,
            2,
            5,
            (i == game->shop.cursor)
                ? 0xffffd65a
                : 0xff2a7662
        );

        if(offer->sold) {
            draw_text(
                x + 29,
                y + 79,
                "SOLD",
                3, 6,
                0xff49655b
            );

            continue;
        }

        /*
         * Artwork backing plate.
         */
        draw_rect(
            x + 19,
            y + 12,
            74,
            105,
            5,
            0xff04120f
        );

        /*
         * Separator.
         */
        draw_rect(
            x + 8,
            y + 121,
            offer_w - 16,
            2,
            5,
            0xff1c5849
        );

        /*
         * Joker name.
         */
        draw_text(
            x + 8,
            y + 130,
            joker_name(
                offer->joker
            ),
            1,
            6,
            0xffffffff
        );

        /*
         * Effect.
         */
        draw_text(
            x + 8,
            y + 147,
            joker_short_effect(
                offer->joker
            ),
            1,
            6,
            0xff799e92
        );

        /*
         * Price module.
         */
        draw_rect(
            x + 67,
            y + 157,
            37,
            20,
            6,
            0xff12392f
        );

        draw_rect(
            x + 67,
            y + 157,
            37,
            2,
            7,
            (i == game->shop.cursor)
                ? 0xffffd65a
                : 0xff28715e
        );

        draw_text(
            x + 72,
            y + 163,
            "$",
            1,
            8,
            0xffffd65a
        );

        int_to_string(
            offer->price,
            buf
        );

        draw_text(
            x + 85,
            y + 163,
            buf,
            1,
            8,
            0xffffffff
        );
    }

    /*
     * ========================================================
     * SELECTED JOKER INFO
     * ========================================================
     */

    draw_rect(
        210, 360,
        410, 65,
        2,
        0xff09251e
    );

    draw_rect(
        210, 360,
        410, 2,
        3,
        0xff1c604e
    );

    const ShopOffer *selected =
        &game->shop.offers[
            game->shop.cursor
        ];

    if(selected->sold) {
        draw_text(
            228, 380,
            "SOLD",
            3, 5,
            0xff49655b
        );
    }
    else {
        draw_text(
            228, 373,
            joker_name(
                selected->joker
            ),
            2, 5,
            0xffe5b6ff
        );

        draw_text(
            228, 401,
            joker_short_effect(
                selected->joker
            ),
            2, 5,
            0xffffffff
        );
    }

    /*
     * Bottom controls.
     */
    draw_text(
        210, 450,
        "A BUY",
        2, 6,
        0xffffffff
    );

    draw_text(
        325, 450,
        "X REROLL",
        2, 6,
        0xffffffff
    );

    draw_text(
        490, 450,
        "START NEXT",
        2, 6,
        0xffffffff
    );
}

static int playing_card_sprite_id(
    const Card *card
) {
    if(!card)
        return -1;

    int rank_index;

    if(card->rank == 14) {
        rank_index = 0;
    }
    else if(
        card->rank >= 2 &&
        card->rank <= 13
    ) {
        rank_index =
            card->rank - 1;
    }
    else {
        return -1;
    }

    int suit_row;

    switch(card->suit) {
        case SUIT_SPADES:
            suit_row = 0;
            break;

        case SUIT_HEARTS:
            suit_row = 1;
            break;

        case SUIT_CLUBS:
            suit_row = 2;
            break;

        case SUIT_DIAMONDS:
            suit_row = 3;
            break;

        default:
            return -1;
    }

    return
        suit_row * 13 +
        rank_index;
}

static void render_cards(
    const Game *game
) {
    const float card_w = 46.0f;
    const float card_h = 72.0f;
    const float card_step = 50.0f;

    const float total =
        card_w +
        (HAND_SIZE - 1) * card_step;

    const float start_x =
        205.0f +
        (415.0f - total) / 2.0f;

    for(int i = 0; i < HAND_SIZE; i++) {
        float x =
            start_x +
            i * card_step;

        float y = 350.0f;

        const Card *card =
            &game->hand[i];

        if(game->scoring.phase != SCORE_IDLE)
            card =
                &game->scoring.played_hand[i];

        if(card->selected)
            y -= 14.0f;

        int active =
            game->scoring.phase == SCORE_CARD &&
            game->scoring.active_card == i;

        if(active) {
            y -= anim_bounce(
                game->scoring.phase_frame,
                22.0f
            );
        }

        draw_rect(
            x + 4,
            y + 6,
            card_w,
            card_h,
            2,
            0xff020806
        );

        if(card->selected || active) {
            draw_rect(
                x - 3,
                y - 3,
                card_w + 6,
                card_h + 6,
                2.5f,
                active
                    ? 0xff67d9ff
                    : 0xffffd65a
            );

            draw_rect(
                x - 1,
                y - 1,
                card_w + 2,
                card_h + 2,
                2.8f,
                0xff102a23
            );
        }

        if(i == game->cursor) {
            draw_rect(
                x + 5,
                y + card_h + 8,
                card_w - 10,
                4,
                5,
                0xffffd65a
            );

            draw_rect(
                x + 14,
                y + card_h + 13,
                card_w - 28,
                2,
                5,
                0xff8a6d19
            );
        }
    }
}

static void render_scoring_effects(
    const Game *game
) {
    if(game->scoring.phase == SCORE_IDLE)
        return;

    char buf[32];

    /*
       Floating chips above active scoring card.
    */
    if(game->scoring.phase == SCORE_CARD &&
       game->scoring.active_card >= 0) {

        int index =
            game->scoring.active_card;

        const float card_w = 46.0f;
        const float card_step = 50.0f;

        const float total =
            card_w +
            (HAND_SIZE - 1) * card_step;

        const float start_x =
            205.0f +
            (415.0f - total) / 2.0f;

        float x =
            start_x +
            index * card_step +
            10.0f;

        float rise =
            (float)game->scoring.phase_frame *
            1.4f;

        if(rise > 24.0f)
            rise = 24.0f;

        float y =
            340.0f - rise;

        draw_text(
            x,
            y,
            "+",
            3,
            8,
            0xff8ab6ff
        );

        int_to_string(
            game->scoring.card_chip_value[index],
            buf
        );

        draw_text(
            x + 14,
            y,
            buf,
            3,
            8,
            0xff8ab6ff
        );
    }

    /*
       Floating Joker contribution.
    */
    if(game->scoring.phase == SCORE_JOKER &&
       game->scoring.active_joker >= 0) {

        int index =
            game->scoring.active_joker;

        float x =
            215.0f +
            index * 84.0f;

        float rise =
            (float)game->scoring.phase_frame *
            1.0f;

        if(rise > 18.0f)
            rise = 18.0f;

        float y =
            115.0f - rise;

        if(game->jokers.chips_added[index] != 0) {
            draw_text(
                x,
                y,
                "+",
                2,
                8,
                0xff8ab6ff
            );

            int_to_string(
                game->jokers.chips_added[index],
                buf
            );

            draw_text(
                x + 10,
                y,
                buf,
                2,
                8,
                0xff8ab6ff
            );

            draw_text(
                x + 34,
                y,
                "CHIPS",
                1,
                8,
                0xff8ab6ff
            );
        }

        if(game->jokers.mult_added[index] != 0) {
            draw_text(
                x,
                y,
                "+",
                2,
                8,
                0xffff6c6c
            );

            int_to_string(
                game->jokers.mult_added[index],
                buf
            );

            draw_text(
                x + 10,
                y,
                buf,
                2,
                8,
                0xffff6c6c
            );

            draw_text(
                x + 34,
                y,
                "MULT",
                1,
                8,
                0xffff6c6c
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

    uint32_t border =
        0xff245c4c;

    uint32_t accent =
        0xff55d9a0;

    if(game->scoring.phase == SCORE_CARD) {
        border = 0xff397ea8;
        accent = 0xff8ab6ff;
    }

    if(game->scoring.phase == SCORE_JOKER) {
        border = 0xff7650a0;
        accent = 0xffd3b5ff;
    }

    if(
        game->scoring.phase == SCORE_TOTAL ||
        game->scoring.phase == SCORE_FINISHED
    ) {
        border = 0xff9e842b;
        accent = 0xffffd65a;
    }

    /*
     * Outer technical frame.
     */
    draw_rect(
        14, 142,
        166, 132,
        3,
        border
    );

    draw_rect(
        17, 145,
        160, 126,
        4,
        0xff0b251e
    );

    /*
     * Top rail.
     */
    draw_rect(
        23, 151,
        148, 2,
        5,
        accent
    );

    draw_text(
        28, 160,
        poker_hand_name(
            game->scoring.final_result.hand
        ),
        2,
        6,
        accent
    );

    /*
     * CHIPS module.
     */
    draw_rect(
        25, 188,
        57, 42,
        5,
        0xff102e35
    );

    draw_text(
        30, 193,
        "CHIPS",
        1,
        6,
        0xff729cc5
    );

    int_to_string(
        game->scoring.display_chips,
        buf
    );

    draw_text(
        30, 211,
        buf,
        3,
        6,
        0xff8ab6ff
    );

    /*
     * X
     */
    draw_text(
        88, 207,
        "X",
        3,
        6,
        0xff81968d
    );

    /*
     * MULT module.
     */
    draw_rect(
        108, 188,
        57, 42,
        5,
        0xff341d25
    );

    draw_text(
        113, 193,
        "MULT",
        1,
        6,
        0xffc66d79
    );

    int_to_string(
        game->scoring.display_mult,
        buf
    );

    draw_text(
        113, 211,
        buf,
        3,
        6,
        0xffff6c6c
    );

    if(
        game->scoring.phase == SCORE_TOTAL ||
        game->scoring.phase == SCORE_FINISHED
    ) {
        draw_rect(
            25, 238,
            140, 25,
            5,
            0xff322d12
        );

        draw_text(
            30, 244,
            "TOTAL",
            1,
            6,
            0xffa69248
        );

        int_to_string(
            game->scoring.display_gain,
            buf
        );

        draw_text(
            85, 242,
            buf,
            2,
            6,
            0xffffd65a
        );
    }

    /*
     * Context message in the playfield.
     */
    if(
        game->scoring.phase == SCORE_CARD &&
        game->scoring.active_card >= 0
    ) {
        int index =
            game->scoring.active_card;

        draw_text(
            360, 185,
            "CARD",
            2,
            6,
            0xff8ab6ff
        );

        draw_text(
            420, 185,
            "+",
            2,
            6,
            0xffffffff
        );

        int_to_string(
            game->scoring.card_chip_value[index],
            buf
        );

        draw_text(
            440, 185,
            buf,
            2,
            6,
            0xffffffff
        );
    }

    if(
        game->scoring.phase == SCORE_JOKER &&
        game->scoring.active_joker >= 0
    ) {
        int index =
            game->scoring.active_joker;

        draw_text(
            350, 185,
            joker_name(
                game->jokers.slots[index].type
            ),
            2,
            6,
            0xffd3b5ff
        );

        if(game->jokers.mult_added[index]) {
            draw_text(
                350, 215,
                "+ MULT",
                2,
                6,
                0xffff6c6c
            );
        }

        if(game->jokers.chips_added[index]) {
            draw_text(
                350, 215,
                "+ CHIPS",
                2,
                6,
                0xff8ab6ff
            );
        }
    }
}

static void render_hud(
    const Game *game
) {
    char buf[32];

    /*
       ======================================================
       LEFT SIDEBAR
       ======================================================
    */

    draw_rect(
        0, 0,
        194, 480,
        1.5f,
        0xff0b211b
    );

    draw_rect(
        10, 12,
        174, 92,
        2.0f,
        0xff102f27
    );

    draw_text(
        22, 22,
        "SMALL BLIND",
        3, 4,
        0xffffe49a
    );

    draw_text(
        22, 55,
        "SCORE",
        2, 4,
        0xff82978d
    );

    int_to_string(
        game->score,
        buf
    );

    draw_text(
        22, 76,
        buf,
        3, 4,
        0xffffffff
    );

    draw_text(
        80, 76,
        "/",
        3, 4,
        0xff82978d
    );

    int_to_string(
        game->blind_target,
        buf
    );

    draw_text(
        100, 76,
        buf,
        3, 4,
        0xffff6c6c
    );

    /*
       Progress.
    */

    draw_rect(
        14, 112,
        166, 8,
        2,
        0xff163b31
    );

    float progress =
        (float)game->score /
        (float)game->blind_target;

    if(progress > 1.0f)
        progress = 1.0f;

    if(progress < 0.0f)
        progress = 0.0f;

    draw_rect(
        14, 112,
        166.0f * progress,
        8,
        3,
        0xff42d69a
    );

    /*
       Static hand result when no animation is running.
    */

    if(game->last_result.hand != HAND_NONE &&
       game->scoring.phase == SCORE_IDLE) {

        draw_rect(
            14, 142,
            166, 132,
            3,
            0xdd10251f
        );

        draw_text(
            28, 153,
            poker_hand_name(
                game->last_result.hand
            ),
            2, 5,
            0xffffd65a
        );

        /*
           Chips x Mult - compact Balatro-style row.
        */
        int_to_string(
            game->last_result.chips,
            buf
        );

        draw_text(
            28, 188,
            buf,
            3, 5,
            0xff8ab6ff
        );

        draw_text(
            82, 188,
            "X",
            3, 5,
            0xffffffff
        );

        int_to_string(
            game->last_result.mult,
            buf
        );

        draw_text(
            108, 188,
            buf,
            3, 5,
            0xffff6c6c
        );

        /*
           Final hand score gets its own line.
        */
        draw_text(
            28, 226,
            "SCORE",
            1, 5,
            0xff82978d
        );

        int_to_string(
            game->last_result.gain,
            buf
        );

        draw_text(
            28, 246,
            buf,
            2, 5,
            0xffffd65a
        );
    }

    /*
       Hands / discards boxes.
    */

    draw_rect(
        14, 294,
        78, 62,
        2,
        0xff1d3a32
    );

    draw_rect(
        102, 294,
        78, 62,
        2,
        0xff1d3a32
    );

    draw_text(
        23, 303,
        "HANDS",
        2, 4,
        0xff8ab6ff
    );

    int_to_string(
        game->hands_left,
        buf
    );

    draw_text(
        45, 329,
        buf,
        4, 4,
        0xffffffff
    );

    draw_text(
        107, 303,
        "DISCARD",
        1, 4,
        0xffff8a8a
    );

    int_to_string(
        game->discards_left,
        buf
    );

    draw_text(
        132, 329,
        buf,
        4, 4,
        0xffffffff
    );

    /*
       Run info.
    */

    draw_text(
        18, 378,
        "BLIND",
        2, 4,
        0xff82978d
    );

    int_to_string(
        game->blind_number,
        buf
    );

    draw_text(
        90, 378,
        buf,
        2, 4,
        0xffffffff
    );

    draw_text(
        18, 404,
        "MONEY",
        2, 4,
        0xff55d98b
    );

    draw_text(
        90, 404,
        "$",
        2, 4,
        0xffffd65a
    );

    int_to_string(
        game->money,
        buf
    );

    draw_text(
        105, 404,
        buf,
        2, 4,
        0xffffffff
    );

    /*
       ======================================================
       PLAY FIELD CONTROLS
       ======================================================
    */

    if(game->round_state == ROUND_PLAYING &&
       game->scoring.phase == SCORE_IDLE) {

        draw_text(
            210, 454,
            "A SELECT",
            2, 5,
            0xffffffff
        );

        draw_text(
            355, 454,
            "X DISCARD",
            2, 5,
            0xffffffff
        );

        draw_text(
            510, 454,
            "START PLAY",
            2, 5,
            0xffffffff
        );
    }

    if(game->round_state == ROUND_CLEARED) {
        draw_rect(
            230, 180,
            380, 75,
            8,
            0xee17362c
        );

        draw_text(
            285, 194,
            "BLIND CLEARED",
            4, 9,
            0xff55d98b
        );

        draw_text(
            355, 230,
            "START SHOP",
            2, 9,
            0xffffffff
        );
    }

    if(game->round_state == ROUND_FAILED) {
        draw_rect(
            230, 180,
            380, 75,
            8,
            0xee321b1b
        );

        draw_text(
            300, 194,
            "BLIND FAILED",
            4, 9,
            0xffff6c6c
        );

        draw_text(
            340, 230,
            "START NEW RUN",
            2, 9,
            0xffffffff
        );
    }
}


/*
 * DREAMLATRO_JOKER_TEXTURE_PASS_V0091
 *
 * Current JokerType values:
 *
 * NONE       = 0
 * BASIC      = 1
 * GREEDY     = 2
 * ACE_UP     = 3
 * PAIR_BUDDY = 4
 * ODD_TODD   = 5
 *
 * Sprite atlas currently uses sprite 0..4 for these
 * five gameplay Jokers.
 */
static int joker_sprite_id(
    JokerType type
) {
    switch(type) {
        case JOKER_BASIC:
            return 0;

        case JOKER_GREEDY:
            return 1;

        case JOKER_ACE_UP:
            return 2;

        case JOKER_PAIR_BUDDY:
            return 3;

        case JOKER_ODD_TODD:
            return 4;

        case JOKER_NONE:
        default:
            return -1;
    }
}

/*
 * Textured representation of owned Jokers.
 *
 * Coordinates mirror the current top Joker row.
 */
static void render_owned_joker_textures(
    const Game *game
) {
    const float slot_w = 64.0f;
    const float slot_h = 68.0f;
    const float gap = 12.0f;

    float start_x;
    float y;

    if(game->screen == SCREEN_SHOP) {
        start_x = 210.0f;
        y = 37.0f;
    }
    else {
        const float total =
            MAX_JOKERS * slot_w +
            (MAX_JOKERS - 1) * gap;

        start_x =
            205.0f +
            (415.0f - total) / 2.0f;

        y = 42.0f;
    }

    for(int i = 0; i < MAX_JOKERS; i++) {
        JokerType type =
            game->jokers.slots[i].type;

        if(type == JOKER_NONE)
            continue;

        int sprite =
            joker_sprite_id(type);

        if(sprite < 0)
            continue;

        float yy = y;

        if(
            game->scoring.phase == SCORE_JOKER &&
            game->scoring.active_joker == i
        ) {
            yy -= anim_bounce(
                game->scoring.phase_frame,
                10.0f
            );
        }

        float x =
            start_x +
            i * (slot_w + gap);

        /*
         * Trigger bloom.
         */
        if(game->jokers.triggered[i]) {
            texture_draw_glow_frame(
                x + 9,
                yy - 1,
                46,
                70,
                20,
                0xffb56cff
            );
        }

        texture_draw_joker(
            sprite,
            x + 9,
            yy - 1,
            46,
            69,
            30
        );
    }
}

static void render_shop_joker_textures(
    const Game *game
) {
    const float offer_w = 112.0f;
    const float offer_h = 181.0f;
    const float offer_gap = 20.0f;

    const float total =
        SHOP_SIZE * offer_w +
        (SHOP_SIZE - 1) * offer_gap;

    const float start_x =
        194.0f +
        (446.0f - total) / 2.0f;

    for(int i = 0; i < SHOP_SIZE; i++) {
        const ShopOffer *offer =
            &game->shop.offers[i];

        if(
            offer->sold ||
            offer->joker == JOKER_NONE
        ) {
            continue;
        }

        int sprite =
            joker_sprite_id(
                offer->joker
            );

        if(sprite < 0)
            continue;

        float card_x =
            start_x +
            i * (offer_w + offer_gap);

        float card_y =
            158.0f;

        /*
         * Selected card gets strong golden arcade bloom.
         */
        if(i == game->shop.cursor) {
            texture_draw_glow_frame(
                card_x - 2,
                card_y - 2,
                offer_w + 4,
                offer_h + 4,
                10,
                0xffffc928
            );

            /*
             * Additional thin luminous rails.
             */
            texture_draw_translucent_rect(
                card_x - 5,
                card_y + 15,
                3,
                offer_h - 30,
                11,
                0x90ffd43b
            );

            texture_draw_translucent_rect(
                card_x + offer_w + 2,
                card_y + 15,
                3,
                offer_h - 30,
                11,
                0x90ffd43b
            );
        }
        else {
            /*
             * Very subtle teal aura on unselected cards.
             */
            texture_draw_glow_frame(
                card_x,
                card_y,
                offer_w,
                offer_h,
                10,
                0xff19a77c
            );
        }

        /*
         * Artwork itself.
         */
        texture_draw_joker(
            sprite,
            card_x + 24,
            card_y + 13,
            64,
            96,
            30
        );
    }
}

static void render_texture_pass(
    const Game *game
) {
    if(!texture_jokers_ready())
        return;

    if(game->screen == SCREEN_SHOP) {
        render_owned_joker_textures(
            game
        );

        render_shop_joker_textures(
            game
        );

        return;
    }

    /*
     * --------------------------------------------------------
     * SELECTED / SCORING CARD GLOW
     * --------------------------------------------------------
     */

    const float card_w = 46.0f;
    const float card_h = 72.0f;
    const float card_step = 50.0f;

    const float total =
        card_w +
        (HAND_SIZE - 1) * card_step;

    const float start_x =
        205.0f +
        (415.0f - total) / 2.0f;

    for(int i = 0; i < HAND_SIZE; i++) {
        const Card *card =
            &game->hand[i];

        if(game->scoring.phase != SCORE_IDLE)
            card =
                &game->scoring.played_hand[i];

        int active =
            game->scoring.phase == SCORE_CARD &&
            game->scoring.active_card == i;

        if(!card->selected && !active)
            continue;

        float x =
            start_x +
            i * card_step;

        float y = 350.0f;

        if(card->selected)
            y -= 14.0f;

        if(active) {
            y -= anim_bounce(
                game->scoring.phase_frame,
                22.0f
            );
        }

        texture_draw_glow_frame(
            x,
            y,
            card_w,
            card_h,
            10,
            active
                ? 0xff54bfff
                : 0xffffc928
        );
    }

    /*
     * --------------------------------------------------------
     * REAL PLAYING CARD SPRITES
     * --------------------------------------------------------
     */

    if(texture_cards_ready()) {
        for(int i = 0; i < HAND_SIZE; i++) {
            const Card *card =
                &game->hand[i];

            if(game->scoring.phase != SCORE_IDLE)
                card =
                    &game->scoring.played_hand[i];

            int sprite =
                playing_card_sprite_id(
                    card
                );

            if(sprite < 0)
                continue;

            float x =
                start_x +
                i * card_step;

            float y = 350.0f;

            if(card->selected)
                y -= 14.0f;

            int active =
                game->scoring.phase == SCORE_CARD &&
                game->scoring.active_card == i;

            if(active) {
                y -= anim_bounce(
                    game->scoring.phase_frame,
                    22.0f
                );
            }

            texture_draw_card(
                sprite,
                x,
                y,
                card_w,
                card_h,
                30
            );
        }
    }

    /*
     * --------------------------------------------------------
     * SCORING PANEL BLOOM
     * --------------------------------------------------------
     */

    if(game->scoring.phase != SCORE_IDLE) {
        unsigned int glow =
            0xff42d69a;

        if(game->scoring.phase == SCORE_CARD)
            glow = 0xff54bfff;

        if(game->scoring.phase == SCORE_JOKER)
            glow = 0xffb56cff;

        if(
            game->scoring.phase == SCORE_TOTAL ||
            game->scoring.phase == SCORE_FINISHED
        ) {
            glow = 0xffffc928;
        }

        texture_draw_glow_frame(
            14,
            142,
            166,
            132,
            9,
            glow
        );
    }

    render_owned_joker_textures(
        game
    );
}



static void draw_text_centered(
    float center_x,
    float y,
    const char *text,
    float scale,
    float z,
    uint32_t color
) {
    /*
     * draw_text() przesuwa kursor dokładnie o:
     *     scale * 4 px
     * na każdy znak.
     */
    float width =
        strlen(text) *
        scale *
        4.0f;

    draw_text(
        center_x - width * 0.5f,
        y,
        text,
        scale,
        z,
        color
    );
}



static void render_main_menu(
    const Game *game
) {
    for(int i = 0; i < 7; i++) {
        draw_rect(
            0,
            24.0f + i * 72.0f,
            640,
            1,
            1,
            0xff163c30
        );
    }

    const char *items[3] = {
        "NEW RUN",
        "OPTIONS",
        "CREDITS"
    };

    /*
     * Środki graficznych buttonów:
     *
     * y=230 h=58 -> center 259
     * y=292 h=58 -> center 321
     * y=354 h=58 -> center 383
     *
     * Font scale 3 ma około 15 px wysokości,
     * więc baseline dajemy ~7 px ponad środek.
     */
    const float text_y[3] = {
        252,
        314,
        376
    };

    for(int i = 0; i < 3; i++) {
        draw_text_centered(
            320,
            text_y[i],
            items[i],
            3,
            30,
            game->menu_cursor == i
                ? 0xffffffff
                : 0xffe5eee9
        );
    }

    draw_text(
        126,
        432,
        "SELECT",
        2,
        30,
        0xff77d9aa
    );

    draw_text(
        290,
        432,
        "BACK",
        2,
        30,
        0xffef6b76
    );

    draw_text(
        438,
        432,
        "QUICK START",
        2,
        30,
        0xffffdf70
    );

    draw_text_centered(
        320,
        462,
        "MATEUSZ OBIREK 2026",
        2,
        30,
        0xff789b8c
    );
}









static void render_options(
    const Game *game
) {
    (void)game;

    draw_text_centered(
        320, 43,
        "OPTIONS",
        5, 30,
        0xffffdf70
    );

    draw_text_centered(
        485, 177,
        "CONTROLS",
        2, 30,
        0xffffdf70
    );

    const char *labels[5] = {
        "SELECT",
        "BACK",
        "DISCARD",
        "PLAY HAND",
        "QUICK START"
    };

    const float ys[5] = {
        211,
        244,
        277,
        310,
        343
    };

    for(int i = 0; i < 5; i++) {
        draw_text(
            432,
            ys[i],
            labels[i],
            2, 30,
            0xffe0ebe6
        );
    }

    draw_text_centered(
        320, 430,
        "B - RETURN TO MENU",
        2, 30,
        0xffef6b76
    );
}













static void render_credits(
    const Game *game
) {
    (void)game;

    draw_text_centered(
        320, 31,
        "DREAMLATRO",
        5, 30,
        0xffffdf70
    );

    draw_text_centered(
        320, 75,
        "A BALATRO-INSPIRED GAME",
        2, 30,
        0xffd2e5dc
    );

    draw_text_centered(
        320, 97,
        "FOR SEGA DREAMCAST",
        2, 30,
        0xff72cfa6
    );

    draw_text_centered(
        320, 168,
        "PROGRAMMING",
        2, 30,
        0xffffdf70
    );

    draw_text_centered(
        320, 195,
        "MATEUSZ OBIREK",
        2, 30,
        0xffffffff
    );

    draw_text_centered(
        320, 265,
        "GRAPHICS",
        2, 30,
        0xffffdf70
    );

    draw_text_centered(
        320, 292,
        "INSPIRED BY BALATRO",
        2, 30,
        0xffffffff
    );

    draw_text_centered(
        320, 368,
        "MATEUSZ OBIREK 2026",
        2, 30,
        0xff8fa99e
    );

    draw_text_centered(
        320, 430,
        "B - BACK",
        2, 30,
        0xffef6b76
    );
}














static void render_menu_texture_pass(
    const Game *game
) {
    if(!texture_menu_ready())
        return;

if(game->screen == SCREEN_MENU) {

        texture_draw_menu_sprite(
            MENU_SPRITE_LOGO,
            140, 24,
            360, 190,
            12
        );

        const float by[3] = {
            230,
            292,
            354
        };

        for(int i = 0; i < 3; i++) {
            texture_draw_menu_sprite(
                game->menu_cursor == i
                    ? MENU_SPRITE_BUTTON_SELECTED
                    : MENU_SPRITE_BUTTON_NORMAL,
                195,
                by[i],
                250,
                58,
                15
            );
        }

        texture_draw_menu_sprite(
            MENU_SPRITE_BTN_A,
            91, 419,
            27, 28,
            20
        );

        texture_draw_menu_sprite(
            MENU_SPRITE_BTN_B,
            255, 419,
            26, 28,
            20
        );

        texture_draw_menu_sprite(
            MENU_SPRITE_BTN_START,
            382, 422,
            48, 23,
            20
        );
    }

    /*
     * OPTIONS
     */
    

    else if(game->screen == SCREEN_OPTIONS) {

        /*
         * Delikatne rays za kontrolerem/panelem.
         */

        /*
         * Dreamcast pad.
         */
        texture_draw_menu_sprite(
            MENU_SPRITE_DREAMCAST_PAD,
            50, 165,
            290, 235,
            10
        );

        /*
         * PANEL_TALL w proporcji zbliżonej
         * do natywnego 200x229.
         */
        texture_draw_menu_sprite(
            MENU_SPRITE_PANEL_TALL,
            375, 158,
            220, 252,
            9
        );

        texture_draw_menu_sprite(
            MENU_SPRITE_BTN_A,
            392, 201,
            25, 26,
            20
        );

        texture_draw_menu_sprite(
            MENU_SPRITE_BTN_B,
            392, 234,
            25, 26,
            20
        );

        texture_draw_menu_sprite(
            MENU_SPRITE_BTN_X,
            392, 267,
            25, 26,
            20
        );

        texture_draw_menu_sprite(
            MENU_SPRITE_BTN_Y,
            392, 300,
            25, 26,
            20
        );

        texture_draw_menu_sprite(
            MENU_SPRITE_BTN_START,
            385, 337,
            36, 17,
            20
        );
    }

    else if(game->screen == SCREEN_CREDITS) {

        /*
         * Sparkles są tylko tłem nagłówka.
         */
        texture_draw_menu_sprite(
            MENU_SPRITE_SPARKLES,
            205, 38,
            230, 49,
            5
        );

        /*
         * DWA osobne panele.
         * PANEL_WIDE ma natywnie 470x131,
         * więc teraz zachowujemy jego charakter.
         */

        texture_draw_menu_sprite(
            MENU_SPRITE_PANEL_WIDE,
            160, 145,
            320, 89,
            9
        );

        texture_draw_menu_sprite(
            MENU_SPRITE_PANEL_WIDE,
            160, 242,
            320, 89,
            9
        );

        /*
         * Dekoracje po bokach.
         */
        texture_draw_menu_sprite(
            MENU_SPRITE_CARD_FAN,
            38, 178,
            105, 83,
            8
        );

        texture_draw_menu_sprite(
            MENU_SPRITE_CARD_BACK,
            517, 178,
            58, 83,
            8
        );

        texture_draw_menu_sprite(
            MENU_SPRITE_CHIP_RED,
            74, 323,
            52, 47,
            8
        );

        texture_draw_menu_sprite(
            MENU_SPRITE_CHIP_BLACK,
            514, 323,
            52, 47,
            8
        );
    }
}













void renderer_init(void) {
    pvr_init_defaults();

    texture_init();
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

    /*
       Main play-field background.
       Sidebar is drawn by render_hud().
    */
    draw_rect(
        194, 0,
        446, 480,
        0.5f,
        0xff0d251d
    );

    if(game->screen == SCREEN_MENU) {
        render_main_menu(game);
    }
    else if(game->screen == SCREEN_OPTIONS) {
        render_options(game);
    }
    else if(game->screen == SCREEN_CREDITS) {
        render_credits(game);
    }
    else if(game->screen == SCREEN_SHOP) {
        render_shop(game);
    }
    else {
        render_hud(game);
        render_jokers(game);
        render_cards(game);
        render_scoring(game);
        render_scoring_effects(game);
    }

    pvr_list_finish();
    /*
     * Textured graphics are rendered separately because
     * the main UI uses PVR_LIST_OP_POLY while ARGB4444
     * sprites use PVR_LIST_TR_POLY.
     */
    pvr_list_begin(PVR_LIST_TR_POLY);

    render_texture_pass(game);
    render_menu_texture_pass(game);

    pvr_list_finish();


    pvr_scene_finish();
}
