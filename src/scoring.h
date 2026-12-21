#ifndef DREAMLATRO_SCORING_H
#define DREAMLATRO_SCORING_H

#include <stdint.h>

#include "types.h"
#include "poker.h"
#include "joker.h"

typedef enum {
    SCORE_IDLE = 0,

    SCORE_HAND_BASE,
    SCORE_CARD,
    SCORE_JOKER,
    SCORE_TOTAL,
    SCORE_FINISHED
} ScorePhase;

typedef struct {
    ScorePhase phase;

    /*
       Complete result calculated at the beginning.
       This is the final target that the animation approaches.
    */
    PokerResult final_result;

    /*
       Values currently shown during animation.
    */
    int display_chips;
    int display_mult;
    int display_gain;

    /*
       Base values before scoring cards and Jokers.
    */
    int base_chips;
    int base_mult;

    /*
       Amount contributed by scoring cards.
    */
    int card_chip_value[HAND_SIZE];

    /*
       Snapshot of played cards.
       The live hand gets replaced only after scoring ends.
    */
    Card played_hand[HAND_SIZE];

    int scoring_card_indices[HAND_SIZE];
    int scoring_card_count;
    int scoring_card_cursor;

    int joker_indices[MAX_JOKERS];
    int joker_count;
    int joker_cursor;

    /*
       Which card/Joker should currently visually pop.
    */
    int active_card;
    int active_joker;

    /*
       Frame timer for current animation step.
    */
    int timer;

    /*
       Number of frames elapsed in the current animation step.
       Renderer uses this for bounce/pulse/floating text.
    */
    int phase_frame;

    /*
       Final score waiting to be transferred to blind score.
    */
    int pending_gain;

    int finished;
} ScoringState;

void scoring_init(ScoringState *state);

void scoring_begin(
    ScoringState *state,
    const Card hand[HAND_SIZE],
    const JokerState *jokers,
    const PokerResult *base_result,
    const PokerResult *final_result
);

void scoring_update(
    ScoringState *state,
    const JokerState *jokers
);

#endif
