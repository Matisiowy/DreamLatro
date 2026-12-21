#ifndef DREAMLATRO_DECK_H
#define DREAMLATRO_DECK_H

#include "types.h"

typedef struct {
    Card cards[DECK_SIZE];
    int position;
} Deck;

void deck_create(Deck *deck);
void deck_shuffle(Deck *deck);
Card deck_draw(Deck *deck);

void hand_deal(Deck *deck, Card hand[HAND_SIZE]);
void hand_sort_by_rank(Card hand[HAND_SIZE]);

#endif
