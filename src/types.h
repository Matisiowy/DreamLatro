#ifndef DREAMLATRO_TYPES_H
#define DREAMLATRO_TYPES_H

#define HAND_SIZE       8
#define MAX_SELECTED    5
#define DECK_SIZE       52

typedef enum {
    SUIT_SPADES = 0,
    SUIT_HEARTS,
    SUIT_CLUBS,
    SUIT_DIAMONDS
} Suit;

typedef struct {
    int rank;
    Suit suit;
    int selected;
} Card;

typedef enum {
    HAND_NONE = 0,
    HAND_HIGH_CARD,
    HAND_PAIR,
    HAND_TWO_PAIR,
    HAND_THREE_KIND,
    HAND_STRAIGHT,
    HAND_FLUSH,
    HAND_FULL_HOUSE,
    HAND_FOUR_KIND,
    HAND_STRAIGHT_FLUSH
} PokerHand;

typedef enum {
    ROUND_PLAYING = 0,
    ROUND_CLEARED,
    ROUND_FAILED
} RoundState;

#endif
