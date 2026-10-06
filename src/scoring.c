#include "scoring.h"

#include <string.h>

#define HAND_BASE_FRAMES  28
#define CARD_FRAMES       22
#define JOKER_FRAMES      28
#define TOTAL_FRAMES      35

static int card_chip_value(int rank) {
    if(rank == 14)
        return 11;

    if(rank >= 10)
        return 10;

    return rank;
}

void scoring_init(ScoringState *state) {
    memset(state, 0, sizeof(*state));

    state->phase = SCORE_IDLE;
    state->active_card = -1;
    state->active_joker = -1;
}

void scoring_begin(
    ScoringState *state,
    const Card hand[HAND_SIZE],
    const JokerState *jokers,
    const PokerResult *base_result,
    const PokerResult *final_result
) {
    scoring_init(state);

    state->phase = SCORE_HAND_BASE;

    state->final_result =
        *final_result;

    memcpy(
        state->played_hand,
        hand,
        sizeof(state->played_hand)
    );

    /*
       poker_evaluate() contains:
       base hand chips + chips from scoring cards.

       Recover pure hand base by subtracting the values
       of the cards that actually score.
    */
    int scoring_card_chips = 0;

    for(int i = 0; i < HAND_SIZE; i++) {
        if(base_result->scoring[i]) {
            int value =
                card_chip_value(
                    hand[i].rank
                );

            state->card_chip_value[i] =
                value;

            scoring_card_chips += value;

            state->scoring_card_indices[
                state->scoring_card_count++
            ] = i;
        }
    }

    state->base_chips =
        base_result->chips -
        scoring_card_chips;

    state->base_mult =
        base_result->mult;

    state->display_chips =
        state->base_chips;

    state->display_mult =
        state->base_mult;

    state->display_gain = 0;

    /*
       Build ordered list of Jokers that actually triggered.
    */
    for(int i = 0; i < MAX_JOKERS; i++) {
        if(jokers->triggered[i]) {
            state->joker_indices[
                state->joker_count++
            ] = i;
        }
    }

    state->pending_gain =
        final_result->gain;

    state->timer =
        HAND_BASE_FRAMES;
    state->phase_frame = 0;
}

void scoring_update(
    ScoringState *state,
    const JokerState *jokers
) {
    if(state->phase == SCORE_IDLE ||
       state->phase == SCORE_FINISHED) {
        return;
    }

    if(state->timer > 0) {
        state->timer--;
        state->phase_frame++;
        return;
    }

    switch(state->phase) {
        case SCORE_HAND_BASE:
            /*
               Start scoring cards.
            */
            if(state->scoring_card_count > 0) {
                state->phase =
                    SCORE_CARD;

                state->scoring_card_cursor = 0;

                state->active_card =
                    state->scoring_card_indices[0];

                state->display_chips +=
                    state->card_chip_value[
                        state->active_card
                    ];

                state->timer =
                    CARD_FRAMES;
                state->phase_frame = 0;
            }
            else if(state->joker_count > 0) {
                state->phase =
                    SCORE_JOKER;

                state->joker_cursor = 0;

                state->active_joker =
                    state->joker_indices[0];

                int j =
                    state->active_joker;

                state->display_chips +=
                    jokers->chips_added[j];

                state->display_mult +=
                    jokers->mult_added[j];

                state->timer =
                    JOKER_FRAMES;
                state->phase_frame = 0;
            }
            else {
                state->phase =
                    SCORE_TOTAL;

                state->active_card = -1;
                state->active_joker = -1;

                state->display_gain =
                    state->display_chips *
                    state->display_mult;

                state->timer =
                    TOTAL_FRAMES;
                state->phase_frame = 0;
            }

            break;

        case SCORE_CARD:
            state->scoring_card_cursor++;

            if(state->scoring_card_cursor <
               state->scoring_card_count) {

                state->active_card =
                    state->scoring_card_indices[
                        state->scoring_card_cursor
                    ];

                state->display_chips +=
                    state->card_chip_value[
                        state->active_card
                    ];

                state->timer =
                    CARD_FRAMES;
                state->phase_frame = 0;
            }
            else {
                state->active_card = -1;

                if(state->joker_count > 0) {
                    state->phase =
                        SCORE_JOKER;

                    state->joker_cursor = 0;

                    state->active_joker =
                        state->joker_indices[0];

                    int j =
                        state->active_joker;

                    state->display_chips +=
                        jokers->chips_added[j];

                    state->display_mult +=
                        jokers->mult_added[j];

                    state->timer =
                        JOKER_FRAMES;
                    state->phase_frame = 0;
                }
                else {
                    state->phase =
                        SCORE_TOTAL;

                    state->display_gain =
                        state->display_chips *
                        state->display_mult;

                    state->timer =
                        TOTAL_FRAMES;
                    state->phase_frame = 0;
                }
            }

            break;

        case SCORE_JOKER:
            state->joker_cursor++;

            if(state->joker_cursor <
               state->joker_count) {

                state->active_joker =
                    state->joker_indices[
                        state->joker_cursor
                    ];

                int j =
                    state->active_joker;

                state->display_chips +=
                    jokers->chips_added[j];

                state->display_mult +=
                    jokers->mult_added[j];

                state->timer =
                    JOKER_FRAMES;
                state->phase_frame = 0;
            }
            else {
                state->active_joker = -1;

                state->phase =
                    SCORE_TOTAL;

                state->display_gain =
                    state->display_chips *
                    state->display_mult;

                state->timer =
                    TOTAL_FRAMES;
                state->phase_frame = 0;
            }

            break;

        case SCORE_TOTAL:
            /*
               Force exact final values in case future
               Joker types change multiplication rules.
            */
            state->display_chips =
                state->final_result.chips;

            state->display_mult =
                state->final_result.mult;

            state->display_gain =
                state->final_result.gain;

            state->phase =
                SCORE_FINISHED;

            state->finished = 1;

            break;

        default:
            break;
    }
}
