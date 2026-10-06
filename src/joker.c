#include "joker.h"

#include <string.h>

void joker_state_init(JokerState *state) {
    memset(state, 0, sizeof(*state));

    for(int i = 0; i < MAX_JOKERS; i++)
        state->slots[i].type = JOKER_NONE;
}

void joker_clear_triggers(JokerState *state) {
    memset(
        state->triggered,
        0,
        sizeof(state->triggered)
    );

    memset(
        state->chips_added,
        0,
        sizeof(state->chips_added)
    );

    memset(
        state->mult_added,
        0,
        sizeof(state->mult_added)
    );
}

int joker_add(
    JokerState *state,
    JokerType type
) {
    if(type == JOKER_NONE)
        return 0;

    for(int i = 0; i < MAX_JOKERS; i++) {
        if(state->slots[i].type == JOKER_NONE) {
            state->slots[i].type = type;

            state->count++;

            return 1;
        }
    }

    return 0;
}

static int is_odd_todd_rank(int rank) {
    return (
        rank == 3 ||
        rank == 5 ||
        rank == 7 ||
        rank == 9 ||
        rank == 14
    );
}

static void apply_joker(
    JokerState *state,
    int slot,
    const Card hand[HAND_SIZE],
    PokerResult *result
) {
    JokerType type =
        state->slots[slot].type;

    int chips = 0;
    int mult = 0;

    switch(type) {
        case JOKER_BASIC:
            mult += 4;
            break;

        case JOKER_GREEDY:
            for(int i = 0; i < HAND_SIZE; i++) {
                if(
                    result->scoring[i] &&
                    hand[i].suit == SUIT_DIAMONDS
                ) {
                    mult += 3;
                }
            }
            break;

        case JOKER_ACE_UP:
            for(int i = 0; i < HAND_SIZE; i++) {
                if(
                    result->scoring[i] &&
                    hand[i].rank == 14
                ) {
                    chips += 15;
                }
            }
            break;

        case JOKER_PAIR_BUDDY:
            if(result->hand == HAND_PAIR)
                mult += 8;
            break;

        case JOKER_ODD_TODD:
            for(int i = 0; i < HAND_SIZE; i++) {
                if(
                    result->scoring[i] &&
                    is_odd_todd_rank(
                        hand[i].rank
                    )
                ) {
                    chips += 10;
                }
            }
            break;

        case JOKER_NONE:
        default:
            break;
    }

    if(chips != 0 || mult != 0) {
        state->triggered[slot] = 1;

        state->chips_added[slot] =
            chips;

        state->mult_added[slot] =
            mult;

        result->chips += chips;
        result->mult += mult;
    }
}

void joker_apply_all(
    JokerState *state,
    const Card hand[HAND_SIZE],
    PokerResult *result
) {
    joker_clear_triggers(state);

    for(int i = 0; i < MAX_JOKERS; i++) {
        if(state->slots[i].type == JOKER_NONE)
            continue;

        apply_joker(
            state,
            i,
            hand,
            result
        );
    }

    result->gain =
        result->chips *
        result->mult;
}

const char *joker_name(JokerType type) {
    switch(type) {
        case JOKER_BASIC:
            return "JOKER";

        case JOKER_GREEDY:
            return "GREEDY";

        case JOKER_ACE_UP:
            return "ACE UP";

        case JOKER_PAIR_BUDDY:
            return "PAIR BUDDY";

        case JOKER_ODD_TODD:
            return "ODD TODD";

        default:
            return "EMPTY";
    }
}

const char *joker_short_effect(JokerType type) {
    switch(type) {
        case JOKER_BASIC:
            return "+4 MULT";

        case JOKER_GREEDY:
            return "DIAMONDS +3";

        case JOKER_ACE_UP:
            return "ACES +15";

        case JOKER_PAIR_BUDDY:
            return "PAIR +8";

        case JOKER_ODD_TODD:
            return "ODD +10";

        default:
            return "";
    }
}
