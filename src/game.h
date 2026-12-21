#ifndef DREAMLATRO_GAME_H
#define DREAMLATRO_GAME_H

#include <stdint.h>
#include "types.h"
#include "deck.h"
#include "poker.h"
#include "joker.h"
#include "shop.h"
#include "scoring.h"
#include "content.h"

typedef enum {
    SCREEN_MENU = 0,
    SCREEN_BLIND_SELECT,
    SCREEN_BLIND,
    SCREEN_SHOP,
    SCREEN_OPTIONS,
    SCREEN_CREDITS,
    SCREEN_SEED, SCREEN_SETUP, SCREEN_COLLECTION, SCREEN_VICTORY, SCREEN_TRACE
} GameScreen;

typedef enum {
    BLIND_SMALL = 0,
    BLIND_BIG,
    BLIND_BOSS
} BlindType;

typedef struct {
    uint32_t seed;
    int seed_cursor;
    uint32_t run_id;
    int origin,difficulty,setup_cursor,boss;
    int hand_level[HAND_STRAIGHT_FLUSH+1];
    int rank_bonus[15];
    int reserve_hands,reserve_discards,bank_bonus;
    int shop_tab,owned_cursor,upgrade_hand,upgrade_rank,upgrade_perk,upgrade_sold[3];
    int hand_count,blind_hands,hand_pattern[HAND_STRAIGHT_FLUSH+1];
    int best_hand,run_won,run_finished;
    int collection_cursor,collection_page;
    int feedback;
    int cache_open,cache_bought,cache_cursor,cache_hand,cache_rank,cache_joker;
    int sort_suit;
    uint32_t trace_rng;
    int trace_seq[24],trace_len,trace_pos,trace_phase,trace_timer,trace_best;

    Deck deck;

    Card hand[HAND_SIZE];

    int cursor;
    int selected_count;

    int score;
    int blind_target;

    /*
     * Run progression.
     *
     * Each Ante:
     * SMALL -> BIG -> BOSS
     */
    int ante;
    BlindType blind_type;
    int blind_number;

    int hands_left;
    int discards_left;

    RoundState round_state;

    PokerResult last_result;

    JokerState jokers;

    int money;
    int last_reward;

    GameScreen screen;

    /*
     * Main menu selection:
     * 0 = New Run
     * 1 = Continue
     * 2 = Options
     * 3 = Credits
     */
    int menu_cursor;
    int menu_frame;

    Shop shop;

    ScoringState scoring;
} Game;

void game_init(Game *game);
void game_start_config(Game *g,uint32_t seed,int origin,int difficulty);
void game_aux(Game *g);
void game_sort(Game *g);
void game_trace_start(Game *g);
void game_trace_input(Game *g,int dir);
PokerResult game_preview(const Game *g);
int game_upgrade_count(const Game *g);
int game_upgrade_price(const Game *g,int idx);
int game_upgrade_available(const Game *g,int idx);
int game_sell_price(const Game *g);

void game_open_seed(Game *game);
void game_start_seeded(Game *game,uint32_t seed);
void game_seed_move(Game *game,int delta);
void game_seed_adjust(Game *game,int delta);
void game_update(Game *game);

void game_move_up(Game *game);
void game_move_down(Game *game);

void game_move_left(Game *game);
void game_move_right(Game *game);

void game_toggle_card(Game *game);
void game_discard(Game *game);
void game_play(Game *game);

void game_blind_select_confirm(Game *game);

void game_back(Game *game);

void game_shop_left(Game *game);
void game_shop_right(Game *game);
void game_shop_buy(Game *game);
void game_shop_reroll(Game *game);
void game_shop_next_blind(Game *game);

#endif
