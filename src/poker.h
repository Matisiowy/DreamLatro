#ifndef DREAMLATRO_POKER_H
#define DREAMLATRO_POKER_H

#include "types.h"

typedef struct {
    PokerHand hand;
    int chips;
    int mult;
    int gain;

    int scoring[HAND_SIZE];
    int card_chips[HAND_SIZE];
} PokerResult;

PokerResult poker_evaluate(
    const Card hand[HAND_SIZE]
);

const char *poker_hand_name(PokerHand hand);

#endif
