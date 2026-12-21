#include "joker.h"
#include "content.h"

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
    if(type <= JOKER_NONE || type >= JOKER_COUNT)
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

typedef enum {SELECT_EQ,LOW,HIGH,RED,BLACK,HAND_EQ,MONEY,HANDS_EQ,DISCARDS,DISCARD_EQ,ANTE,HANDS,FIRST,NO_FACE,FACE,SUITS,SUITS_EQ,BOSS,UPGRADES} Condition;
typedef struct {const char *name,*effect;Condition cond;int arg,chips,mult,rarity;} Extra;
static const Extra extras[]={
#define J(id,name,effect,cond,arg,chips,mult,rarity) {name,effect,cond,arg,chips,mult,rarity},
#include "joker_extra.def"
#undef J
};
static const Extra *extra(JokerType t){return t>=JOKER_ANTENNA&&t<JOKER_COUNT?&extras[t-JOKER_ANTENNA]:0;}
int joker_rarity(JokerType t){const Extra *e=extra(t);return e?e->rarity:0;}
int joker_price(JokerType t){return 4+joker_rarity(t)*2+(t%3==0);}
int joker_remove(JokerState *s,int i){if(i<0||i>=s->count)return 0;for(int j=i;j<s->count-1;j++)s->slots[j]=s->slots[j+1];s->slots[--s->count].type=JOKER_NONE;joker_clear_triggers(s);return 1;}
static int extra_factor(const Extra *e,const Card *h,const PokerResult *r,const JokerContext *c){
 int selected=0,low=0,high=0,red=0,black=0,face=0,mask=0,suits=0;
 for(int i=0;i<HAND_SIZE;i++){if(h[i].selected){selected++;mask|=1<<h[i].suit;}if(!r->scoring[i])continue;
 low+=h[i].rank<=e->arg;high+=h[i].rank>=e->arg;red+=h[i].suit==SUIT_HEARTS||h[i].suit==SUIT_DIAMONDS;black+=h[i].suit==SUIT_SPADES||h[i].suit==SUIT_CLUBS;face+=h[i].rank>=11&&h[i].rank<=13;}
 for(int i=0;i<4;i++)suits+=(mask>>i)&1;
 switch(e->cond){
 case SELECT_EQ:return selected==e->arg;case LOW:return low;case HIGH:return high;case RED:return red;case BLACK:return black;case HAND_EQ:return r->hand==e->arg;
 case MONEY:return (c->money>50?50:c->money)/e->arg;case HANDS_EQ:return c->hands==e->arg;case DISCARDS:return c->discards;case DISCARD_EQ:return c->discards==e->arg;case ANTE:return c->ante;case HANDS:return c->hands;case FIRST:return c->first;case NO_FACE:return face==0;case FACE:return face;case SUITS:return suits>=e->arg;case SUITS_EQ:return suits==e->arg;case BOSS:return c->boss;case UPGRADES:return c->upgrades;
 }return 0;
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
    PokerResult *result,const JokerContext *context
) {
    JokerType type =
        state->slots[slot].type;

    int chips = 0;
    int mult = 0;

    const Extra *e=extra(type);
    if(e){int f=extra_factor(e,hand,result,context);chips=e->chips*f;mult=e->mult*f;}
    else switch(type) {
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

        case JOKER_LUSTY:
            for(int i = 0; i < HAND_SIZE; i++) {
                if(result->scoring[i] &&
                   hand[i].suit == SUIT_HEARTS)
                    mult += 3;
            }
            break;

        case JOKER_WRATHFUL:
            for(int i = 0; i < HAND_SIZE; i++) {
                if(result->scoring[i] &&
                   hand[i].suit == SUIT_SPADES)
                    mult += 3;
            }
            break;

        case JOKER_GLUTTONOUS:
            for(int i = 0; i < HAND_SIZE; i++) {
                if(result->scoring[i] &&
                   hand[i].suit == SUIT_CLUBS)
                    mult += 3;
            }
            break;

        case JOKER_EVEN_STEVEN:
            for(int i = 0; i < HAND_SIZE; i++) {
                int r = hand[i].rank;

                if(result->scoring[i] &&
                   r >= 2 &&
                   r <= 10 &&
                   (r % 2) == 0)
                    mult += 4;
            }
            break;

        case JOKER_FIBONACCI:
            for(int i = 0; i < HAND_SIZE; i++) {
                int r = hand[i].rank;

                if(result->scoring[i] &&
                   (r == 14 ||
                    r == 2 ||
                    r == 3 ||
                    r == 5 ||
                    r == 8))
                    mult += 8;
            }
            break;

        case JOKER_TRIPLE_THREAT:
            if(result->hand == HAND_THREE_KIND)
                mult += 12;
            break;

        case JOKER_STRAIGHT_MAN:
            if(result->hand == HAND_STRAIGHT)
                mult += 10;
            break;

        case JOKER_FLUSH_FEVER:
            if(result->hand == HAND_FLUSH)
                mult += 10;
            break;

        case JOKER_FULL_HOUSE:
            if(result->hand == HAND_FULL_HOUSE)
                mult += 14;
            break;

        case JOKER_BANNER:
            /*
             * Tymczasowo flat chips.
             * Później przekażemy tu discards_left.
             */
            chips += 8*context->discards;
            break;

        case JOKER_HALF: {
            int scoring_cards = 0;

            for(int i = 0; i < HAND_SIZE; i++) {
                if(result->scoring[i])
                    scoring_cards++;
            }

            if(scoring_cards <= 3)
                mult += 10;

            break;
        }

        case JOKER_MYSTIC_SUMMIT:
            /*
             * Docelowo zależny od 0 discardów.
             * Na razie niewielki flat Mult.
             */
            if(context->discards==0)mult += 8;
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

void joker_apply_context(
    JokerState *state,
    const Card hand[HAND_SIZE],
    PokerResult *result,const JokerContext *context
) {
    joker_clear_triggers(state);

    for(int i = 0; i < MAX_JOKERS; i++) {
        if(state->slots[i].type == JOKER_NONE)
            continue;

        apply_joker(
            state,
            i,
            hand,
            result,context
        );
    }

    result->gain =
        score_product(result->chips,result->mult);
}

void joker_apply_all(JokerState *s,const Card h[HAND_SIZE],PokerResult *r){JokerContext c={0};joker_apply_context(s,h,r,&c);}
const char *joker_name(JokerType type) {
    const Extra *e=extra(type);if(e)return e->name;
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

        case JOKER_LUSTY:
            return "LUSTY";

        case JOKER_WRATHFUL:
            return "WRATHFUL";

        case JOKER_GLUTTONOUS:
            return "GLUTTONOUS";

        case JOKER_EVEN_STEVEN:
            return "EVEN STEVEN";

        case JOKER_FIBONACCI:
            return "FIBONACCI";

        case JOKER_TRIPLE_THREAT:
            return "TRIPLE THREAT";

        case JOKER_STRAIGHT_MAN:
            return "STRAIGHT MAN";

        case JOKER_FLUSH_FEVER:
            return "FLUSH FEVER";

        case JOKER_FULL_HOUSE:
            return "FULL HOUSE";

        case JOKER_BANNER:
            return "BANNER";

        case JOKER_HALF:
            return "HALF JOKER";

        case JOKER_MYSTIC_SUMMIT:
            return "MYSTIC SUMMIT";

        default:
            return "EMPTY";
    }
}

const char *joker_short_effect(JokerType type) {
    const Extra *e=extra(type);if(e)return e->effect;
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

        case JOKER_LUSTY:
            return "HEARTS +3";

        case JOKER_WRATHFUL:
            return "SPADES +3";

        case JOKER_GLUTTONOUS:
            return "CLUBS +3";

        case JOKER_EVEN_STEVEN:
            return "EVEN +4";

        case JOKER_FIBONACCI:
            return "A2358 +8";

        case JOKER_TRIPLE_THREAT:
            return "3 KIND +12";

        case JOKER_STRAIGHT_MAN:
            return "STRAIGHT +10";

        case JOKER_FLUSH_FEVER:
            return "FLUSH +10";

        case JOKER_FULL_HOUSE:
            return "HOUSE +14";

        case JOKER_BANNER:
            return "+8 CHIPS/DISCARD";

        case JOKER_HALF:
            return "<=3 +10";

        case JOKER_MYSTIC_SUMMIT:
            return "0 DISCARDS +8";

        default:
            return "";
    }
}
