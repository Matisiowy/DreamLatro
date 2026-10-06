#include "shop.h"

#include <stdlib.h>

static JokerType random_joker(void) {
    /*
       JOKER_NONE = 0
       Actual Jokers currently occupy 1..5.
    */
    return (JokerType)(1 + rand() % 5);
}

static int joker_price(JokerType type) {
    switch(type) {
        case JOKER_BASIC:
            return 4;

        case JOKER_GREEDY:
            return 5;

        case JOKER_ACE_UP:
            return 5;

        case JOKER_PAIR_BUDDY:
            return 6;

        case JOKER_ODD_TODD:
            return 5;

        default:
            return 4;
    }
}

void shop_generate(Shop *shop) {
    shop->cursor = 0;
    shop->reroll_cost = 1;

    for(int i = 0; i < SHOP_SIZE; i++) {
        JokerType type;

        /*
           Avoid duplicates inside one shop roll.
        */
        int duplicate;

        do {
            duplicate = 0;
            type = random_joker();

            for(int j = 0; j < i; j++) {
                if(shop->offers[j].joker == type) {
                    duplicate = 1;
                    break;
                }
            }
        } while(duplicate);

        shop->offers[i].joker = type;
        shop->offers[i].price =
            joker_price(type);

        shop->offers[i].sold = 0;
    }
}

void shop_reroll(Shop *shop) {
    shop_generate(shop);
}
