#include <kos.h>
#include <dc/pvr.h>
#include <dc/maple.h>
#include <dc/maple/controller.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

KOS_INIT_FLAGS(INIT_DEFAULT);

#define HAND_SIZE       8
#define MAX_SELECTED    5
#define DECK_SIZE       52

typedef enum {
    SUIT_SPADES = 0,
    SUIT_HEARTS,
    SUIT_CLUBS,
    SUIT_DIAMONDS
} Suit;

typedef struct {
    int rank;               /* 2..14 */
    Suit suit;
    int selected;
} Card;

typedef enum {
    HAND_NONE = 0,
    HAND_HIGH_CARD,
    HAND_PAIR,
    HAND_TWO_PAIR,
    HAND_THREE_KIND,
    HAND_STRAIGHT,
    HAND_FLUSH,
    HAND_FULL_HOUSE,
    HAND_FOUR_KIND,
    HAND_STRAIGHT_FLUSH
} PokerHand;

static Card deck[DECK_SIZE];
static Card hand[HAND_SIZE];

static int deck_pos = 0;
static int cursor = 0;
static int selected_count = 0;

static int score = 0;
static int blind_target = 300;
static int hands_left = 4;
static int discards_left = 3;

static PokerHand last_hand = HAND_NONE;
static int last_chips = 0;
static int last_mult = 0;
static int last_gain = 0;

/* Cards from the previous played hand which actually scored. */
static int last_scoring[HAND_SIZE] = {0};

typedef enum {
    ROUND_PLAYING = 0,
    ROUND_CLEARED,
    ROUND_FAILED
} RoundState;

static RoundState round_state = ROUND_PLAYING;
static int blind_number = 1;

/* =========================================================
   DRAWING
   ========================================================= */

static void draw_rect(float x, float y,
                      float w, float h,
                      float z,
                      uint32_t color) {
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

/* =========================================================
   TINY 3x5 FONT
   ========================================================= */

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
    {' ',{0,0,0,0,0}}
};

static const uint8_t *find_glyph(char c) {
    unsigned int i;

    for(i = 0; i < sizeof(glyphs)/sizeof(glyphs[0]); i++) {
        if(glyphs[i].c == c)
            return glyphs[i].rows;
    }

    return glyphs[sizeof(glyphs)/sizeof(glyphs[0]) - 1].rows;
}

static void draw_char(float x, float y,
                      char c, float scale,
                      float z, uint32_t color) {
    const uint8_t *rows = find_glyph(c);

    for(int yy = 0; yy < 5; yy++) {
        for(int xx = 0; xx < 3; xx++) {
            if(rows[yy] & (1 << (2 - xx))) {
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

static void draw_text(float x, float y,
                      const char *text,
                      float scale,
                      float z,
                      uint32_t color) {
    while(*text) {
        draw_char(x, y, *text, scale, z, color);
        x += scale * 4.0f;
        text++;
    }
}

static void int_to_string(int value, char *out) {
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
        temp[i++] = '0' + (value % 10);
        value /= 10;
    }

    for(j = 0; j < i; j++)
        out[j] = temp[i - j - 1];

    out[i] = 0;
}

/* =========================================================
   DECK
   ========================================================= */

static void create_deck(void) {
    int i = 0;

    for(int suit = 0; suit < 4; suit++) {
        for(int rank = 2; rank <= 14; rank++) {
            deck[i].rank = rank;
            deck[i].suit = (Suit)suit;
            deck[i].selected = 0;
            i++;
        }
    }
}

static void shuffle_deck(void) {
    for(int i = DECK_SIZE - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Card tmp = deck[i];
        deck[i] = deck[j];
        deck[j] = tmp;
    }

    deck_pos = 0;
}

static Card draw_card(void) {
    if(deck_pos >= DECK_SIZE) {
        create_deck();
        shuffle_deck();
    }

    Card c = deck[deck_pos++];
    c.selected = 0;

    return c;
}

static void deal_hand(void) {
    for(int i = 0; i < HAND_SIZE; i++)
        hand[i] = draw_card();
}

static void sort_hand_by_rank(void) {
    for(int i = 0; i < HAND_SIZE - 1; i++) {
        for(int j = i + 1; j < HAND_SIZE; j++) {
            int swap = 0;

            if(hand[j].rank < hand[i].rank) {
                swap = 1;
            }
            else if(hand[j].rank == hand[i].rank &&
                    hand[j].suit < hand[i].suit) {
                swap = 1;
            }

            if(swap) {
                Card tmp = hand[i];
                hand[i] = hand[j];
                hand[j] = tmp;
            }
        }
    }
}

static void replace_selected(void) {
    for(int i = 0; i < HAND_SIZE; i++) {
        if(hand[i].selected)
            hand[i] = draw_card();
    }

    selected_count = 0;
    sort_hand_by_rank();
}

/* =========================================================
   POKER
   ========================================================= */

static int card_chip_value(int rank) {
    if(rank == 14)
        return 11;

    if(rank >= 10)
        return 10;

    return rank;
}

static PokerHand evaluate_selected(int *chips, int *mult) {
    int ranks[15];
    int suits[4];
    int selected_indices[MAX_SELECTED];
    int n = 0;

    memset(ranks, 0, sizeof(ranks));
    memset(suits, 0, sizeof(suits));
    memset(last_scoring, 0, sizeof(last_scoring));

    for(int i = 0; i < HAND_SIZE; i++) {
        if(hand[i].selected && n < MAX_SELECTED) {
            selected_indices[n++] = i;
            ranks[hand[i].rank]++;
            suits[hand[i].suit]++;
        }
    }

    if(n == 0) {
        *chips = 0;
        *mult = 0;
        return HAND_NONE;
    }

    int pair_count = 0;
    int pair_rank_1 = 0;
    int pair_rank_2 = 0;
    int three_rank = 0;
    int four_rank = 0;

    for(int r = 2; r <= 14; r++) {
        if(ranks[r] == 2) {
            pair_count++;

            if(r > pair_rank_1) {
                pair_rank_2 = pair_rank_1;
                pair_rank_1 = r;
            }
            else if(r > pair_rank_2) {
                pair_rank_2 = r;
            }
        }

        if(ranks[r] == 3)
            three_rank = r;

        if(ranks[r] == 4)
            four_rank = r;
    }

    int flush = 0;

    if(n == 5) {
        for(int suit = 0; suit < 4; suit++) {
            if(suits[suit] == 5) {
                flush = 1;
                break;
            }
        }
    }

    int straight = 0;

    if(n == 5) {
        int unique = 0;

        for(int r = 2; r <= 14; r++) {
            if(ranks[r])
                unique++;
        }

        if(unique == 5) {
            int consecutive = 0;

            for(int r = 2; r <= 14; r++) {
                if(ranks[r]) {
                    consecutive++;

                    if(consecutive >= 5) {
                        straight = 1;
                        break;
                    }
                }
                else {
                    consecutive = 0;
                }
            }

            /* Ace-low straight: A 2 3 4 5 */
            if(ranks[14] &&
               ranks[2] &&
               ranks[3] &&
               ranks[4] &&
               ranks[5]) {
                straight = 1;
            }
        }
    }

    PokerHand result;
    int score_all = 0;
    int scoring_rank_a = 0;
    int scoring_rank_b = 0;

    if(straight && flush) {
        result = HAND_STRAIGHT_FLUSH;
        *chips = 100;
        *mult = 8;
        score_all = 1;
    }
    else if(four_rank) {
        result = HAND_FOUR_KIND;
        *chips = 60;
        *mult = 7;
        scoring_rank_a = four_rank;
    }
    else if(three_rank && pair_count >= 1 && n == 5) {
        result = HAND_FULL_HOUSE;
        *chips = 40;
        *mult = 4;
        score_all = 1;
    }
    else if(flush) {
        result = HAND_FLUSH;
        *chips = 35;
        *mult = 4;
        score_all = 1;
    }
    else if(straight) {
        result = HAND_STRAIGHT;
        *chips = 30;
        *mult = 4;
        score_all = 1;
    }
    else if(three_rank) {
        result = HAND_THREE_KIND;
        *chips = 30;
        *mult = 3;
        scoring_rank_a = three_rank;
    }
    else if(pair_count >= 2) {
        result = HAND_TWO_PAIR;
        *chips = 20;
        *mult = 2;
        scoring_rank_a = pair_rank_1;
        scoring_rank_b = pair_rank_2;
    }
    else if(pair_count == 1) {
        result = HAND_PAIR;
        *chips = 10;
        *mult = 2;
        scoring_rank_a = pair_rank_1;
    }
    else {
        result = HAND_HIGH_CARD;
        *chips = 5;
        *mult = 1;

        int highest_rank = -1;
        int highest_index = -1;

        for(int i = 0; i < n; i++) {
            int idx = selected_indices[i];

            if(hand[idx].rank > highest_rank) {
                highest_rank = hand[idx].rank;
                highest_index = idx;
            }
        }

        if(highest_index >= 0)
            last_scoring[highest_index] = 1;
    }

    if(score_all) {
        for(int i = 0; i < n; i++)
            last_scoring[selected_indices[i]] = 1;
    }
    else if(result != HAND_HIGH_CARD) {
        for(int i = 0; i < n; i++) {
            int idx = selected_indices[i];
            int rank = hand[idx].rank;

            if(rank == scoring_rank_a ||
               (scoring_rank_b && rank == scoring_rank_b)) {
                last_scoring[idx] = 1;
            }
        }
    }

    for(int i = 0; i < HAND_SIZE; i++) {
        if(last_scoring[i])
            *chips += card_chip_value(hand[i].rank);
    }

    return result;
}

static const char *hand_name(PokerHand h) {
    switch(h) {
        case HAND_HIGH_CARD:      return "HIGH CARD";
        case HAND_PAIR:           return "PAIR";
        case HAND_TWO_PAIR:       return "TWO PAIR";
        case HAND_THREE_KIND:     return "THREE KIND";
        case HAND_STRAIGHT:       return "STRAIGHT";
        case HAND_FLUSH:          return "FLUSH";
        case HAND_FULL_HOUSE:     return "FULL HOUSE";
        case HAND_FOUR_KIND:      return "FOUR KIND";
        case HAND_STRAIGHT_FLUSH: return "STRAIGHT FLUSH";
        default:                  return "";
    }
}

/* =========================================================
   GAME ACTIONS
   ========================================================= */

static void clear_last_result(void) {
    last_hand = HAND_NONE;
    last_chips = 0;
    last_mult = 0;
    last_gain = 0;
    memset(last_scoring, 0, sizeof(last_scoring));
}

static void start_blind(int advance_blind) {
    if(advance_blind) {
        blind_number++;
        blind_target += 200;
    }

    score = 0;
    hands_left = 4;
    discards_left = 3;
    selected_count = 0;
    cursor = 0;
    round_state = ROUND_PLAYING;

    clear_last_result();

    create_deck();
    shuffle_deck();
    deal_hand();
    sort_hand_by_rank();
}

static void toggle_card(void) {
    if(round_state != ROUND_PLAYING)
        return;

    if(hand[cursor].selected) {
        hand[cursor].selected = 0;
        selected_count--;
    }
    else if(selected_count < MAX_SELECTED) {
        hand[cursor].selected = 1;
        selected_count++;
    }
}

static void discard_cards(void) {
    if(round_state != ROUND_PLAYING)
        return;

    if(selected_count == 0)
        return;

    if(discards_left <= 0)
        return;

    memset(last_scoring, 0, sizeof(last_scoring));

    replace_selected();
    discards_left--;
}

static void play_hand(void) {
    if(round_state == ROUND_CLEARED) {
        start_blind(1);
        return;
    }

    if(round_state == ROUND_FAILED) {
        start_blind(0);
        return;
    }

    if(selected_count == 0)
        return;

    if(hands_left <= 0)
        return;

    last_hand = evaluate_selected(&last_chips, &last_mult);

    last_gain = last_chips * last_mult;
    score += last_gain;

    hands_left--;

    /*
       Keep scoring flags long enough for the result,
       then replace the played cards.
    */
    int scoring_ranks[HAND_SIZE];
    memset(scoring_ranks, 0, sizeof(scoring_ranks));

    for(int i = 0; i < HAND_SIZE; i++) {
        if(last_scoring[i])
            scoring_ranks[i] = 1;
    }

    replace_selected();

    /*
       New cards should not inherit the previous hand highlight.
       Result remains visible in HUD.
    */
    memset(last_scoring, 0, sizeof(last_scoring));

    if(score >= blind_target) {
        round_state = ROUND_CLEARED;
    }
    else if(hands_left <= 0) {
        round_state = ROUND_FAILED;
    }
}

/* =========================================================
   CARD RENDERING
   ========================================================= */

static void rank_string(int rank, char *out) {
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

static void draw_suit(float x, float y,
                      Suit suit,
                      float scale,
                      float z) {
    uint32_t color =
        (suit == SUIT_HEARTS ||
         suit == SUIT_DIAMONDS)
        ? 0xffdc3434
        : 0xff202020;

    static const uint8_t heart[5] = {
        0x0a, /* 01010 */
        0x1f, /* 11111 */
        0x1f,
        0x0e, /* 01110 */
        0x04  /* 00100 */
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
        0x15, /* 10101 */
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
            if(bitmap[yy] & (1 << (4 - xx))) {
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

static void render_cards(void) {
    const float card_w = 62.0f;
    const float card_h = 90.0f;
    const float spacing = 7.0f;

    const float total =
        HAND_SIZE * card_w +
        (HAND_SIZE - 1) * spacing;

    const float start_x =
        (640.0f - total) / 2.0f;

    for(int i = 0; i < HAND_SIZE; i++) {
        float x = start_x + i * (card_w + spacing);
        float y = 292.0f;

        if(hand[i].selected)
            y -= 18.0f;

        draw_rect(
            x + 4, y + 5,
            card_w, card_h,
            2.0f,
            0x66000000
        );

        draw_rect(
            x, y,
            card_w, card_h,
            3.0f,
            0xfff3f1e9
        );

        uint32_t card_color =
            (hand[i].suit == SUIT_HEARTS ||
             hand[i].suit == SUIT_DIAMONDS)
            ? 0xffd93636
            : 0xff202020;

        char rank[3];
        rank_string(hand[i].rank, rank);

        draw_text(
            x + 7,
            y + 7,
            rank,
            3.0f,
            4.0f,
            card_color
        );

        draw_suit(
            x + 23,
            y + 39,
            hand[i].suit,
            5.0f,
            4.0f
        );

        if(i == cursor) {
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

/* =========================================================
   HUD
   ========================================================= */

static void render_hud(void) {
    char buf[32];

    draw_text(
        28, 28,
        "DREAMLATRO",
        4,
        4,
        0xffffffff
    );

    draw_text(
        28, 57,
        "SMALL BLIND",
        3,
        4,
        0xff9bc7b1
    );

    draw_text(
        230, 57,
        "BLIND",
        2,
        4,
        0xff82978d
    );

    int_to_string(blind_number, buf);

    draw_text(
        300, 57,
        buf,
        2,
        4,
        0xffffffff
    );

    int_to_string(score, buf);
    draw_text(
        420, 28,
        buf,
        4,
        4,
        0xffffffff
    );

    draw_text(
        470, 28,
        "/",
        4,
        4,
        0xff82978d
    );

    int_to_string(blind_target, buf);
    draw_text(
        490, 28,
        buf,
        4,
        4,
        0xffffffff
    );

    draw_text(
        28, 105,
        "HANDS",
        3,
        4,
        0xff8ab6ff
    );

    int_to_string(hands_left, buf);
    draw_text(
        105, 105,
        buf,
        3,
        4,
        0xffffffff
    );

    draw_text(
        155, 105,
        "DISCARDS",
        3,
        4,
        0xffff8a8a
    );

    int_to_string(discards_left, buf);
    draw_text(
        270, 105,
        buf,
        3,
        4,
        0xffffffff
    );

    if(last_hand != HAND_NONE) {
        draw_text(
            28, 155,
            hand_name(last_hand),
            4,
            4,
            0xffffd65a
        );

        int_to_string(last_chips, buf);

        draw_text(
            28, 185,
            buf,
            4,
            4,
            0xff8ab6ff
        );

        draw_text(
            90, 185,
            "X",
            4,
            4,
            0xffffffff
        );

        int_to_string(last_mult, buf);

        draw_text(
            115, 185,
            buf,
            4,
            4,
            0xffff6c6c
        );

        draw_text(
            155, 185,
            "=",
            4,
            4,
            0xffffffff
        );

        int_to_string(last_gain, buf);

        draw_text(
            185, 185,
            buf,
            4,
            4,
            0xffffd65a
        );
    }

    if(round_state == ROUND_PLAYING) {
        draw_text(
            28, 435,
            "A SELECT",
            2,
            4,
            0xffffffff
        );

        draw_text(
            220, 435,
            "X DISCARD",
            2,
            4,
            0xffffffff
        );

        draw_text(
            435, 435,
            "START PLAY",
            2,
            4,
            0xffffffff
        );
    }
    else if(round_state == ROUND_CLEARED) {
        draw_rect(
            105, 395,
            430, 58,
            6.0f,
            0xee17362c
        );

        draw_text(
            160, 407,
            "BLIND CLEARED",
            4,
            7,
            0xff55d98b
        );

        draw_text(
            218, 435,
            "START NEXT",
            2,
            7,
            0xffffffff
        );
    }
    else {
        draw_rect(
            105, 395,
            430, 58,
            6.0f,
            0xee321b1b
        );

        draw_text(
            175, 407,
            "BLIND FAILED",
            4,
            7,
            0xffff6c6c
        );

        draw_text(
            210, 435,
            "START RETRY",
            2,
            7,
            0xffffffff
        );
    }
}

/* =========================================================
   FRAME
   ========================================================= */

static void render(void) {
    pvr_wait_ready();
    pvr_scene_begin();

    pvr_list_begin(PVR_LIST_OP_POLY);

    pvr_poly_cxt_t cxt;
    pvr_poly_hdr_t hdr;

    pvr_poly_cxt_col(&cxt, PVR_LIST_OP_POLY);
    pvr_poly_compile(&hdr, &cxt);
    pvr_prim(&hdr, sizeof(hdr));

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

    /* progress bar */

    draw_rect(
        28, 78,
        570, 8,
        2,
        0xff29453b
    );

    float progress =
        (float)score / (float)blind_target;

    if(progress > 1.0f)
        progress = 1.0f;

    draw_rect(
        28, 78,
        570.0f * progress,
        8,
        3,
        0xff55b77b
    );

    render_hud();
    render_cards();

    pvr_list_finish();
    pvr_scene_finish();
}

/* =========================================================
   MAIN
   ========================================================= */

int main(int argc, char **argv) {
    pvr_init_defaults();

    srand((unsigned int)time(NULL));

    create_deck();
    shuffle_deck();
    deal_hand();
    sort_hand_by_rank();

    maple_device_t *controller;
    cont_state_t *state;

    uint32_t old_buttons = 0;

    while(1) {
        controller =
            maple_enum_type(
                0,
                MAPLE_FUNC_CONTROLLER
            );

        if(controller) {
            state =
                (cont_state_t *)
                maple_dev_status(controller);

            if(state) {
                uint32_t buttons =
                    state->buttons;

                if((buttons & CONT_DPAD_LEFT) &&
                   !(old_buttons & CONT_DPAD_LEFT)) {

                    cursor--;

                    if(cursor < 0)
                        cursor = HAND_SIZE - 1;
                }

                if((buttons & CONT_DPAD_RIGHT) &&
                   !(old_buttons & CONT_DPAD_RIGHT)) {

                    cursor++;

                    if(cursor >= HAND_SIZE)
                        cursor = 0;
                }

                if((buttons & CONT_A) &&
                   !(old_buttons & CONT_A)) {

                    toggle_card();
                }

                if((buttons & CONT_X) &&
                   !(old_buttons & CONT_X)) {

                    discard_cards();
                }

                if((buttons & CONT_START) &&
                   !(old_buttons & CONT_START)) {

                    play_hand();
                }

                old_buttons = buttons;
            }
        }

        render();
    }

    return 0;
}
