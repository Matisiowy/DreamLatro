#include "game.h"

#include <string.h>

static void clear_result(Game *game) {
    memset(
        &game->last_result,
        0,
        sizeof(game->last_result)
    );

    game->last_result.hand = HAND_NONE;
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

    clear_result(game);

    deck_create(&game->deck);
    deck_shuffle(&game->deck);

    hand_deal(
        &game->deck,
        game->hand
    );

    hand_sort_by_rank(game->hand);
}

void game_init(Game *game) {
    memset(game, 0, sizeof(*game));

    game->blind_target = 300;
    game->blind_number = 1;

    start_blind(game, 0);
}

void game_move_left(Game *game) {
    if(game->round_state != ROUND_PLAYING)
        return;

    game->cursor--;

    if(game->cursor < 0)
        game->cursor = HAND_SIZE - 1;
}

void game_move_right(Game *game) {
    if(game->round_state != ROUND_PLAYING)
        return;

    game->cursor++;

    if(game->cursor >= HAND_SIZE)
        game->cursor = 0;
}

void game_toggle_card(Game *game) {
    if(game->round_state != ROUND_PLAYING)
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
    if(game->round_state != ROUND_PLAYING)
        return;

    if(game->selected_count == 0)
        return;

    if(game->discards_left <= 0)
        return;

    replace_selected(game);

    game->discards_left--;
}

void game_play(Game *game) {
    if(game->round_state == ROUND_CLEARED) {
        start_blind(game, 1);
        return;
    }

    if(game->round_state == ROUND_FAILED) {
        start_blind(game, 0);
        return;
    }

    if(game->selected_count == 0)
        return;

    if(game->hands_left <= 0)
        return;

    game->last_result =
        poker_evaluate(game->hand);

    game->score +=
        game->last_result.gain;

    game->hands_left--;

    replace_selected(game);

    if(game->score >= game->blind_target) {
        game->round_state =
            ROUND_CLEARED;
    }
    else if(game->hands_left <= 0) {
        game->round_state =
            ROUND_FAILED;
    }
}
