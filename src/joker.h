#ifndef DREAMLATRO_JOKER_H
#define DREAMLATRO_JOKER_H

#include "types.h"
#include "poker.h"

#define MAX_JOKERS 5

typedef enum {
    JOKER_NONE = 0,

    JOKER_BASIC,
    JOKER_GREEDY,
    JOKER_ACE_UP,
    JOKER_PAIR_BUDDY,
    JOKER_ODD_TODD,

    JOKER_LUSTY,
    JOKER_WRATHFUL,
    JOKER_GLUTTONOUS,

    JOKER_EVEN_STEVEN,
    JOKER_FIBONACCI,

    JOKER_TRIPLE_THREAT,
    JOKER_STRAIGHT_MAN,
    JOKER_FLUSH_FEVER,
    JOKER_FULL_HOUSE,

    JOKER_BANNER,
    JOKER_HALF,
    JOKER_MYSTIC_SUMMIT,

#define J(id,name,effect,cond,arg,chips,mult,rarity) JOKER_##id,
#include "joker_extra.def"
#undef J
    JOKER_COUNT
} JokerType;

typedef struct {
    JokerType type;
} Joker;

typedef struct {
    Joker slots[MAX_JOKERS];
    int count;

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

typedef struct {int money,hands,discards,ante,boss,first,upgrades;} JokerContext;
int joker_price(JokerType type);
int joker_rarity(JokerType type);
int joker_remove(JokerState *state,int index);
void joker_apply_context(JokerState *state,const Card hand[HAND_SIZE],PokerResult *result,const JokerContext *context);
void joker_apply_all(
    JokerState *state,
    const Card hand[HAND_SIZE],
    PokerResult *result
);

const char *joker_name(JokerType type);
const char *joker_short_effect(JokerType type);

#endif
