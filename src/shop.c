#include "shop.h"

#include "rng.h"

static JokerType random_joker(void) {
    JokerType t; do {t=(JokerType)(1+run_rng_shop(JOKER_COUNT-1));} while(run_rng_shop(4)<(unsigned)joker_rarity(t));return t;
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
    int cost=shop->reroll_cost;shop_generate(shop);shop->reroll_cost=cost<12?cost+1:12;
}
