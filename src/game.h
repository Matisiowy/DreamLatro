#ifndef DREAMLATRO_GAME_H
#define DREAMLATRO_GAME_H

#include "types.h"
#include "deck.h"
#include "poker.h"
#include "joker.h"
#include "shop.h"
#include "scoring.h"

typedef enum {
    SCREEN_BLIND = 0,
    SCREEN_SHOP
} GameScreen;

typedef struct {
    Deck deck;

    Card hand[HAND_SIZE];

    int cursor;
    int selected_count;

    int score;
    int blind_target;
    int blind_number;

    int hands_left;
    int discards_left;

    RoundState round_state;

    PokerResult last_result;

    JokerState jokers;

    int money;
    int last_reward;

    GameScreen screen;
    Shop shop;

    ScoringState scoring;
} Game;

void game_init(Game *game);
void game_update(Game *game);

void game_move_left(Game *game);
void game_move_right(Game *game);

void game_toggle_card(Game *game);
void game_discard(Game *game);
void game_play(Game *game);

void game_shop_left(Game *game);
void game_shop_right(Game *game);
void game_shop_buy(Game *game);
void game_shop_reroll(Game *game);
void game_shop_next_blind(Game *game);

#endif
