#include "deck.h"

#include "rng.h"

void deck_create(Deck *deck) {
    int i = 0;

    for(int suit = 0; suit < 4; suit++) {
        for(int rank = 2; rank <= 14; rank++) {
            deck->cards[i].rank = rank;
            deck->cards[i].suit = (Suit)suit;
            deck->cards[i].selected = 0;
            i++;
        }
    }

    deck->position = 0;
}

void deck_shuffle(Deck *deck) {
    for(int i = DECK_SIZE - 1; i > 0; i--) {
        int j = run_rng_deck(i + 1);

        Card tmp = deck->cards[i];
        deck->cards[i] = deck->cards[j];
        deck->cards[j] = tmp;
    }

    deck->position = 0;
}

Card deck_draw(Deck *deck) {
    if(deck->position >= DECK_SIZE) {
        deck_create(deck);
        deck_shuffle(deck);
    }

    Card card = deck->cards[deck->position++];

    card.selected = 0;

    return card;
}

void hand_deal(Deck *deck, Card hand[HAND_SIZE]) {
    for(int i = 0; i < HAND_SIZE; i++)
        hand[i] = deck_draw(deck);
}

void hand_sort_by_rank(Card hand[HAND_SIZE]) {
    for(int i = 0; i < HAND_SIZE - 1; i++) {
        for(int j = i + 1; j < HAND_SIZE; j++) {
            int swap = 0;

            if(hand[j].rank < hand[i].rank) {
                swap = 1;
            }
            else if(hand[j].rank == hand[i].rank &&
                    hand[j].suit < hand[i].suit) {
                swap = 1;
            }

            if(swap) {
                Card tmp = hand[i];
                hand[i] = hand[j];
                hand[j] = tmp;
            }
        }
    }
}
