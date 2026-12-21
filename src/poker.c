#include "poker.h"

#include <string.h>

static int card_chip_value(int rank) {
    if(rank == 14)
        return 11;

    if(rank >= 10)
        return 10;

    return rank;
}

PokerResult poker_evaluate(
    const Card hand[HAND_SIZE]
) {
    PokerResult result;

    memset(&result, 0, sizeof(result));

    int ranks[15];
    int suits[4];
    int selected_indices[MAX_SELECTED];

    memset(ranks, 0, sizeof(ranks));
    memset(suits, 0, sizeof(suits));

    int n = 0;

    for(int i = 0; i < HAND_SIZE; i++) {
        if(hand[i].selected && n < MAX_SELECTED) {
            selected_indices[n++] = i;

            ranks[hand[i].rank]++;
            suits[hand[i].suit]++;
        }
    }

    if(n == 0) {
        result.hand = HAND_NONE;
        return result;
    }

    int pair_count = 0;
    int pair_rank_1 = 0;
    int pair_rank_2 = 0;
    int three_rank = 0;
    int four_rank = 0;

    for(int rank = 2; rank <= 14; rank++) {
        if(ranks[rank] == 2) {
            pair_count++;

            if(rank > pair_rank_1) {
                pair_rank_2 = pair_rank_1;
                pair_rank_1 = rank;
            }
            else if(rank > pair_rank_2) {
                pair_rank_2 = rank;
            }
        }

        if(ranks[rank] == 3)
            three_rank = rank;

        if(ranks[rank] == 4)
            four_rank = rank;
    }

    int flush = 0;

    if(n == 5) {
        for(int suit = 0; suit < 4; suit++) {
            if(suits[suit] == 5) {
                flush = 1;
                break;
            }
        }
    }

    int straight = 0;

    if(n == 5) {
        int unique = 0;

        for(int rank = 2; rank <= 14; rank++) {
            if(ranks[rank])
                unique++;
        }

        if(unique == 5) {
            int consecutive = 0;

            for(int rank = 2; rank <= 14; rank++) {
                if(ranks[rank]) {
                    consecutive++;

                    if(consecutive >= 5) {
                        straight = 1;
                        break;
                    }
                }
                else {
                    consecutive = 0;
                }
            }

            if(ranks[14] &&
               ranks[2] &&
               ranks[3] &&
               ranks[4] &&
               ranks[5]) {
                straight = 1;
            }
        }
    }

    int score_all = 0;
    int scoring_rank_a = 0;
    int scoring_rank_b = 0;

    if(straight && flush) {
        result.hand = HAND_STRAIGHT_FLUSH;
        result.chips = 100;
        result.mult = 8;

        score_all = 1;
    }
    else if(four_rank) {
        result.hand = HAND_FOUR_KIND;
        result.chips = 60;
        result.mult = 7;

        scoring_rank_a = four_rank;
    }
    else if(three_rank &&
            pair_count >= 1 &&
            n == 5) {

        result.hand = HAND_FULL_HOUSE;
        result.chips = 40;
        result.mult = 4;

        score_all = 1;
    }
    else if(flush) {
        result.hand = HAND_FLUSH;
        result.chips = 35;
        result.mult = 4;

        score_all = 1;
    }
    else if(straight) {
        result.hand = HAND_STRAIGHT;
        result.chips = 30;
        result.mult = 4;

        score_all = 1;
    }
    else if(three_rank) {
        result.hand = HAND_THREE_KIND;
        result.chips = 30;
        result.mult = 3;

        scoring_rank_a = three_rank;
    }
    else if(pair_count >= 2) {
        result.hand = HAND_TWO_PAIR;
        result.chips = 20;
        result.mult = 2;

        scoring_rank_a = pair_rank_1;
        scoring_rank_b = pair_rank_2;
    }
    else if(pair_count == 1) {
        result.hand = HAND_PAIR;
        result.chips = 10;
        result.mult = 2;

        scoring_rank_a = pair_rank_1;
    }
    else {
        result.hand = HAND_HIGH_CARD;
        result.chips = 5;
        result.mult = 1;

        int highest_rank = -1;
        int highest_index = -1;

        for(int i = 0; i < n; i++) {
            int index = selected_indices[i];

            if(hand[index].rank > highest_rank) {
                highest_rank = hand[index].rank;
                highest_index = index;
            }
        }

        if(highest_index >= 0)
            result.scoring[highest_index] = 1;
    }

    if(score_all) {
        for(int i = 0; i < n; i++)
            result.scoring[selected_indices[i]] = 1;
    }
    else if(result.hand != HAND_HIGH_CARD) {
        for(int i = 0; i < n; i++) {
            int index = selected_indices[i];
            int rank = hand[index].rank;

            if(rank == scoring_rank_a ||
               (scoring_rank_b &&
                rank == scoring_rank_b)) {

                result.scoring[index] = 1;
            }
        }
    }

    for(int i = 0; i < HAND_SIZE; i++) {
        if(result.scoring[i]) {
            result.card_chips[i]=card_chip_value(hand[i].rank);
            result.chips += result.card_chips[i];
        }
    }

    result.gain =
        result.chips * result.mult;

    return result;
}

const char *poker_hand_name(PokerHand hand) {
    switch(hand) {
        case HAND_HIGH_CARD:
            return "HIGH CARD";

        case HAND_PAIR:
            return "PAIR";

        case HAND_TWO_PAIR:
            return "TWO PAIR";

        case HAND_THREE_KIND:
            return "THREE KIND";

        case HAND_STRAIGHT:
            return "STRAIGHT";

        case HAND_FLUSH:
            return "FLUSH";

        case HAND_FULL_HOUSE:
            return "FULL HOUSE";

        case HAND_FOUR_KIND:
            return "FOUR KIND";

        case HAND_STRAIGHT_FLUSH:
            return "STRAIGHT FLUSH";

        default:
            return "";
    }
}
