#ifndef DREAMLATRO_JOKER_H
#define DREAMLATRO_JOKER_H

#include "types.h"
#include "poker.h"

#define MAX_JOKERS 5

typedef enum {
    JOKER_NONE = 0,

    /* +4 Mult */
    JOKER_BASIC,

    /* +3 Mult for every scoring Diamond */
    JOKER_GREEDY,

    /* +15 Chips for every scoring Ace */
    JOKER_ACE_UP,

    /* +8 Mult when played hand is Pair */
    JOKER_PAIR_BUDDY,

    /* +10 Chips for scoring 3,5,7,9,A */
    JOKER_ODD_TODD
} JokerType;

typedef struct {
    JokerType type;
} Joker;

typedef struct {
    Joker slots[MAX_JOKERS];
    int count;

    /*
       Information about the most recent scoring pass.
       Used by renderer and later by scoring animations.
    */
    int triggered[MAX_JOKERS];

    int chips_added[MAX_JOKERS];
    int mult_added[MAX_JOKERS];
} JokerState;

void joker_state_init(JokerState *state);

int joker_add(
    JokerState *state,
    JokerType type
);

void joker_clear_triggers(
    JokerState *state
);

void joker_apply_all(
    JokerState *state,
    const Card hand[HAND_SIZE],
    PokerResult *result
);

const char *joker_name(JokerType type);
const char *joker_short_effect(JokerType type);

#endif
