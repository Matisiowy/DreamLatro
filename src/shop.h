#ifndef DREAMLATRO_SHOP_H
#define DREAMLATRO_SHOP_H

#include "joker.h"

#define SHOP_SIZE 3

typedef struct {
    JokerType joker;
    int price;
    int sold;
} ShopOffer;

typedef struct {
    ShopOffer offers[SHOP_SIZE];
    int cursor;
    int reroll_cost;
} Shop;

void shop_generate(Shop *shop);
void shop_reroll(Shop *shop);

#endif
