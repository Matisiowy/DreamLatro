#include "game.h"

#include <string.h>

static void clear_result(Game *game) {
    memset(
        &game->last_result,
        0,
        sizeof(game->last_result)
    );

    game->last_result.hand = HAND_NONE;

    joker_clear_triggers(
        &game->jokers
    );
}

static void replace_selected(Game *game) {
    for(int i = 0; i < HAND_SIZE; i++) {
        if(game->hand[i].selected) {
            game->hand[i] =
                deck_draw(&game->deck);
        }
    }

    game->selected_count = 0;

    hand_sort_by_rank(game->hand);
}

static void start_blind(
    Game *game,
    int advance
) {
    if(advance) {
        game->blind_number++;
        game->blind_target += 200;
    }

    game->score = 0;

    game->hands_left = 4;
    game->discards_left = 3;

    game->selected_count = 0;
    game->cursor = 0;

    game->round_state = ROUND_PLAYING;
    game->screen = SCREEN_BLIND;

    scoring_init(
        &game->scoring
    );

    clear_result(game);

    deck_create(&game->deck);
    deck_shuffle(&game->deck);

    hand_deal(
        &game->deck,
        game->hand
    );

    hand_sort_by_rank(game->hand);
}

static void start_new_run(Game *game) {
    memset(game, 0, sizeof(*game));

    game->blind_target = 300;
    game->blind_number = 1;

    game->money = 0;
    game->last_reward = 0;

    joker_state_init(
        &game->jokers
    );

    /*
       No free starter Joker anymore.
       Jokers now come from the shop.
    */

    start_blind(game, 0);
}

static void enter_shop(Game *game) {
    /*
       Reward:
       $4 for clearing the blind
       + $1 for every unused hand.
    */
    game->last_reward =
        4 + game->hands_left;

    game->money +=
        game->last_reward;

    game->screen = SCREEN_SHOP;

    shop_generate(
        &game->shop
    );

    joker_clear_triggers(
        &game->jokers
    );
}

void game_init(Game *game) {
    start_new_run(game);
}

void game_move_left(Game *game) {
    if(game->screen == SCREEN_SHOP) {
        game_shop_left(game);
        return;
    }

    if(game->round_state != ROUND_PLAYING)
        return;

    if(game->scoring.phase != SCORE_IDLE)
        return;

    game->cursor--;

    if(game->cursor < 0)
        game->cursor = HAND_SIZE - 1;
}

void game_move_right(Game *game) {
    if(game->screen == SCREEN_SHOP) {
        game_shop_right(game);
        return;
    }

    if(game->round_state != ROUND_PLAYING)
        return;

    if(game->scoring.phase != SCORE_IDLE)
        return;

    game->cursor++;

    if(game->cursor >= HAND_SIZE)
        game->cursor = 0;
}

void game_toggle_card(Game *game) {
    if(game->screen == SCREEN_SHOP) {
        game_shop_buy(game);
        return;
    }

    if(game->round_state != ROUND_PLAYING)
        return;

    if(game->scoring.phase != SCORE_IDLE)
        return;

    Card *card =
        &game->hand[game->cursor];

    if(card->selected) {
        card->selected = 0;
        game->selected_count--;
    }
    else if(game->selected_count < MAX_SELECTED) {
        card->selected = 1;
        game->selected_count++;
    }
}

void game_discard(Game *game) {
    if(game->screen == SCREEN_SHOP) {
        game_shop_reroll(game);
        return;
    }

    if(game->round_state != ROUND_PLAYING)
        return;

    if(game->scoring.phase != SCORE_IDLE)
        return;

    if(game->selected_count == 0)
        return;

    if(game->discards_left <= 0)
        return;

    clear_result(game);

    replace_selected(game);

    game->discards_left--;
}

void game_play(Game *game) {
    /*
       START on the shop means:
       leave shop and begin next blind.
    */
    if(game->screen == SCREEN_SHOP) {
        game_shop_next_blind(game);
        return;
    }

    /*
       Player acknowledged successful blind.
       Award money and open the shop.
    */
    if(game->round_state == ROUND_CLEARED) {
        enter_shop(game);
        return;
    }

    /*
       Losing any blind kills the entire run.
    */
    if(game->round_state == ROUND_FAILED) {
        start_new_run(game);
        return;
    }

    if(game->selected_count == 0)
        return;

    if(game->hands_left <= 0)
        return;

    if(game->scoring.phase != SCORE_IDLE)
        return;

    /*
       First evaluate pure poker.
    */
    PokerResult base_result =
        poker_evaluate(game->hand);

    /*
       Copy it and apply Jokers to obtain the
       eventual final result.
    */
    game->last_result =
        base_result;

    joker_apply_all(
        &game->jokers,
        game->hand,
        &game->last_result
    );

    /*
       Do NOT add score yet.
       Begin animated scoring sequence.
    */
    scoring_begin(
        &game->scoring,
        game->hand,
        &game->jokers,
        &base_result,
        &game->last_result
    );
}

void game_update(Game *game) {
    if(game->screen != SCREEN_BLIND)
        return;

    if(game->scoring.phase == SCORE_IDLE)
        return;

    if(game->scoring.phase == SCORE_FINISHED &&
       game->scoring.finished) {

        /*
           Animation is complete.
           NOW transfer points into blind score.
        */
        game->score +=
            game->scoring.pending_gain;

        game->hands_left--;

        replace_selected(game);

        scoring_init(
            &game->scoring
        );

        if(game->score >= game->blind_target) {
            game->round_state =
                ROUND_CLEARED;

            /*
               Blind is over.
               Gameplay remains frozen until START.
            */
            scoring_init(
                &game->scoring
            );
        }
        else if(game->hands_left <= 0) {
            game->round_state =
                ROUND_FAILED;

            /*
               Run is dead.
               Completely stop the scoring/gameplay state.
            */
            scoring_init(
                &game->scoring
            );

            game->selected_count = 0;

            for(int i = 0; i < HAND_SIZE; i++)
                game->hand[i].selected = 0;
        }

        return;
    }

    scoring_update(
        &game->scoring,
        &game->jokers
    );
}

void game_shop_left(Game *game) {
    if(game->screen != SCREEN_SHOP)
        return;

    game->shop.cursor--;

    if(game->shop.cursor < 0)
        game->shop.cursor =
            SHOP_SIZE - 1;
}

void game_shop_right(Game *game) {
    if(game->screen != SCREEN_SHOP)
        return;

    game->shop.cursor++;

    if(game->shop.cursor >= SHOP_SIZE)
        game->shop.cursor = 0;
}

void game_shop_buy(Game *game) {
    if(game->screen != SCREEN_SHOP)
        return;

    ShopOffer *offer =
        &game->shop.offers[
            game->shop.cursor
        ];

    if(offer->sold)
        return;

    if(game->money < offer->price)
        return;

    if(game->jokers.count >= MAX_JOKERS)
        return;

    if(!joker_add(
        &game->jokers,
        offer->joker
    )) {
        return;
    }

    game->money -=
        offer->price;

    offer->sold = 1;
}

void game_shop_reroll(Game *game) {
    if(game->screen != SCREEN_SHOP)
        return;

    int cost =
        game->shop.reroll_cost;

    if(game->money < cost)
        return;

    game->money -= cost;

    shop_reroll(
        &game->shop
    );
}

void game_shop_next_blind(Game *game) {
    if(game->screen != SCREEN_SHOP)
        return;

    start_blind(game, 1);
}
