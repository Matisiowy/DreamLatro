#include "game.h"
#include "texture.h"
#include "rng.h"

#include <string.h>
#include <stdio.h>

static void clear_result(Game *game) {
    memset(
        &game->last_result,
        0,
        sizeof(game->last_result)
    );

    game->last_result.hand = HAND_NONE;

    joker_clear_triggers(
        &game->jokers
    );
}

static void replace_selected(Game *game) {
    for(int i = 0; i < HAND_SIZE; i++) {
        if(game->hand[i].selected) {
            Card c;int duplicate;
            do {c=deck_draw(&game->deck);duplicate=0;for(int j=0;j<HAND_SIZE;j++)if(j!=i&&c.rank==game->hand[j].rank&&c.suit==game->hand[j].suit)duplicate=1;} while(duplicate);
            game->hand[i]=c;
        }
    }

    game->selected_count = 0;

    hand_sort_by_rank(game->hand);game->sort_suit=0;
}

static int blind_reward_for(
    BlindType type
) {
    switch(type) {
        case BLIND_SMALL:
            return 3;

        case BLIND_BIG:
            return 4;

        case BLIND_BOSS:
            return 5;

        default:
            return 3;
    }
}

static void advance_blind(
    Game *game
) {

    switch(game->blind_type) {
        case BLIND_SMALL:
            game->blind_type =
                BLIND_BIG;
            break;

        case BLIND_BIG:
            game->blind_type =
                BLIND_BOSS;
            break;

        case BLIND_BOSS:
            game->blind_type =
                BLIND_SMALL;

            game->ante++;
            break;

        default:
            game->blind_type =
                BLIND_SMALL;
            break;
    }

    game->blind_number++;
    game->boss=boss_for(game->seed,game->ante);
}

static void start_blind(
    Game *game
) {
    game->blind_target =
        run_target(game->ante,game->blind_type,game->difficulty,game->boss);

    game->score = 0;

    const Origin *o=&origins[game->origin];
    game->hands_left=o->hands+game->reserve_hands;
    game->discards_left=o->discards+game->reserve_discards;
    if(game->blind_type==BLIND_BOSS){if(game->boss==0&&game->discards_left>0)game->discards_left--;if(game->boss==4&&game->hands_left>1)game->hands_left--;}
    game->blind_hands=0;memset(game->hand_pattern,0,sizeof game->hand_pattern);

    game->selected_count = 0;
    game->cursor = 0;

    game->round_state = ROUND_PLAYING;
    game->screen = SCREEN_BLIND;

    scoring_init(
        &game->scoring
    );

    clear_result(game);

    deck_create(&game->deck);
    deck_shuffle(&game->deck);

    hand_deal(
        &game->deck,
        game->hand
    );

    hand_sort_by_rank(game->hand);game->sort_suit=0;
}

void game_start_config(Game *game,uint32_t seed,int origin,int difficulty) {
    if(origin<0||origin>=ORIGIN_COUNT||difficulty<0||difficulty>=DIFFICULTY_COUNT)return;
    /*
     * Leave MENU VRAM mode before entering the run.
     *
     * From this point cards, Jokers and gameplay UI own VRAM.
     */
    if(!texture_load_game()) {
        printf(
            "DreamLatro: cannot start run - "
            "GAME texture mode failed\n"
        );

        return;
    }

    memset(game, 0, sizeof(*game));

    game->seed=seed;game->run_id=run_random_seed();game->origin=origin;game->difficulty=difficulty;game->boss=boss_for(seed,1);
    for(int i=1;i<=HAND_STRAIGHT_FLUSH;i++)game->hand_level[i]=1;
    run_rng_seed(seed);
    scoring_init(&game->scoring);
    game->ante = 1;
    game->blind_type = BLIND_SMALL;
    game->blind_number = 1;

    game->money = origins[origin].money;
    game->last_reward = 0;

    joker_state_init(
        &game->jokers
    );

    /*
       No free starter Joker anymore.
       Jokers now come from the shop.
    */

    game->blind_target =
        run_target(game->ante,game->blind_type,game->difficulty,game->boss);

    game->screen =
        SCREEN_BLIND_SELECT;
}

void game_start_seeded(Game *g,uint32_t seed){game_start_config(g,seed,0,0);}
static void upgrade_generate(Game *g){
 g->upgrade_hand=1+run_rng_shop(HAND_STRAIGHT_FLUSH);
 g->upgrade_rank=2+run_rng_shop(13);
 g->upgrade_perk=run_rng_shop(3);
 memset(g->upgrade_sold,0,sizeof g->upgrade_sold);
}
int game_upgrade_count(const Game *g){int n=g->reserve_hands+g->reserve_discards+g->bank_bonus;for(int i=1;i<=HAND_STRAIGHT_FLUSH;i++)n+=g->hand_level[i]>0?g->hand_level[i]-1:0;for(int i=2;i<=14;i++)n+=g->rank_bonus[i]/5;return n;}
int game_upgrade_price(const Game *g,int i){return i==0?4+g->hand_level[g->upgrade_hand]/3:i==1?4+g->rank_bonus[g->upgrade_rank]/5:7;}
int game_upgrade_available(const Game *g,int i){
 if(i<0||i>2||g->upgrade_sold[i])return 0;
 if(i==0)return g->hand_level[g->upgrade_hand]<MAX_HAND_LEVEL;
 if(i==1)return g->rank_bonus[g->upgrade_rank]<MAX_UPGRADE*5;
 return g->upgrade_perk==0?g->reserve_hands<2:g->upgrade_perk==1?g->reserve_discards<2:g->bank_bonus<2;
}
int game_sell_price(const Game *g){return g->owned_cursor>=0&&g->owned_cursor<g->jokers.count?joker_price(g->jokers.slots[g->owned_cursor].type)/2:0;}
static void buy_upgrade(Game *g){
 int i=g->shop.cursor,p=game_upgrade_price(g,i);
 if(!game_upgrade_available(g,i)||g->money<p){g->feedback=1;return;}
 if(i==0)g->hand_level[g->upgrade_hand]++;
 else if(i==1)g->rank_bonus[g->upgrade_rank]+=5;
 else if(g->upgrade_perk==0)g->reserve_hands++;else if(g->upgrade_perk==1)g->reserve_discards++;else g->bank_bonus++;
 g->upgrade_sold[i]=1;g->money-=p;g->feedback=2;
}
static void enter_shop(Game *game) {
    /*
       Blind reward:
       Small = $3
       Big   = $4
       Boss  = $5

       Plus $1 for every unused hand.
    */
    game->last_reward =
        blind_reward_for(
            game->blind_type
        ) +
        game->hands_left;
    int interest=game->money/5;if(interest>4)interest=4;
    game->last_reward+=interest+origins[game->origin].interest+game->bank_bonus;

    game->money +=
        game->last_reward;

    game->screen = SCREEN_SHOP;game->shop_tab=0;game->owned_cursor=0;game->feedback=0;game->cache_open=0;game->cache_bought=0;game->cache_cursor=0;

    shop_generate(
        &game->shop
    );

    upgrade_generate(game);
    joker_clear_triggers(
        &game->jokers
    );
}

void game_init(Game *game) {
    memset(game, 0, sizeof(*game));

    game->screen = SCREEN_MENU;
    game->menu_cursor = 0;
    game->menu_frame = 0;

    joker_state_init(
        &game->jokers
    );

    scoring_init(
        &game->scoring
    );
}

static void trace_append(Game *g){
 uint32_t x=g->trace_rng;x^=x<<13;x^=x>>17;x^=x<<5;g->trace_rng=x?x:1;
 if(g->trace_len<24)g->trace_seq[g->trace_len++]=x&3;
 g->trace_pos=0;g->trace_phase=0;g->trace_timer=36;
}
void game_trace_start(Game *g){g->screen=SCREEN_TRACE;g->trace_rng=run_random_seed();g->trace_len=0;g->trace_best=0;trace_append(g);}
void game_trace_input(Game *g,int dir){
 if(g->screen!=SCREEN_TRACE||g->trace_phase!=2)return;
 if(dir!=g->trace_seq[g->trace_pos]){g->trace_phase=3;return;}
 if(++g->trace_pos==g->trace_len){g->trace_best=g->trace_len;if(g->trace_len==24){g->trace_phase=3;return;}trace_append(g);}
}
static void trace_update(Game *g){
 if(g->trace_phase>1)return;
 if(--g->trace_timer>0)return;
 if(g->trace_phase==0){g->trace_phase=1;g->trace_timer=16;return;}
 if(++g->trace_pos>=g->trace_len){g->trace_pos=0;g->trace_phase=2;return;}
 g->trace_phase=0;g->trace_timer=36;
}
void game_move_up(Game *game) {
    if(game->screen==SCREEN_TRACE){game_trace_input(game,0);return;}
    if(game->screen==SCREEN_SETUP){game->setup_cursor=1-game->setup_cursor;return;}
    if(game->screen==SCREEN_SHOP){if(game->cache_open)return;game->shop_tab=(game->shop_tab+3)%4;game->feedback=0;return;}
    if(game->screen==SCREEN_COLLECTION){game->collection_cursor=(game->collection_cursor+JOKER_COUNT-1-6)%(JOKER_COUNT-1);return;}
    if(game->screen != SCREEN_MENU)
        return;

    game->menu_cursor--;

    if(game->menu_cursor < 0)
        game->menu_cursor = 4;
}

void game_move_down(Game *game) {
    if(game->screen==SCREEN_TRACE){game_trace_input(game,2);return;}
    if(game->screen==SCREEN_SETUP){game->setup_cursor=1-game->setup_cursor;return;}
    if(game->screen==SCREEN_SHOP){if(game->cache_open)return;game->shop_tab=(game->shop_tab+1)%4;game->feedback=0;return;}
    if(game->screen==SCREEN_COLLECTION){game->collection_cursor=(game->collection_cursor+6)%(JOKER_COUNT-1);return;}
    if(game->screen != SCREEN_MENU)
        return;

    game->menu_cursor++;

    if(game->menu_cursor > 4)
        game->menu_cursor = 0;
}

void game_move_left(Game *game) {
    if(game->screen==SCREEN_TRACE){game_trace_input(game,3);return;}
    if(game->screen==SCREEN_SHOP&&game->shop_tab==3){game->cache_cursor=(game->cache_cursor+3+(-1))%3;return;}
    if(game->screen==SCREEN_SETUP){if(game->setup_cursor==0)game->origin=(game->origin+ORIGIN_COUNT+(-1))%ORIGIN_COUNT;else game->difficulty=(game->difficulty+DIFFICULTY_COUNT+(-1))%DIFFICULTY_COUNT;return;}
    if(game->screen==SCREEN_COLLECTION){game->collection_cursor=(game->collection_cursor+JOKER_COUNT-1+(-1))%(JOKER_COUNT-1);return;}
    if(game->screen==SCREEN_SHOP&&game->shop_tab==2){int n=game->jokers.count;if(n)game->owned_cursor=(game->owned_cursor+n+(-1))%n;game->feedback=0;return;}
    if(game->screen == SCREEN_SHOP) {
        game_shop_left(game);
        return;
    }

    if(game->screen != SCREEN_BLIND || game->round_state != ROUND_PLAYING)
        return;

    if(game->scoring.phase != SCORE_IDLE)
        return;

    game->cursor--;

    if(game->cursor < 0)
        game->cursor = HAND_SIZE - 1;
}

void game_move_right(Game *game) {
    if(game->screen==SCREEN_TRACE){game_trace_input(game,1);return;}
    if(game->screen==SCREEN_SHOP&&game->shop_tab==3){game->cache_cursor=(game->cache_cursor+3+(1))%3;return;}
    if(game->screen==SCREEN_SETUP){if(game->setup_cursor==0)game->origin=(game->origin+ORIGIN_COUNT+(1))%ORIGIN_COUNT;else game->difficulty=(game->difficulty+DIFFICULTY_COUNT+(1))%DIFFICULTY_COUNT;return;}
    if(game->screen==SCREEN_COLLECTION){game->collection_cursor=(game->collection_cursor+JOKER_COUNT-1+(1))%(JOKER_COUNT-1);return;}
    if(game->screen==SCREEN_SHOP&&game->shop_tab==2){int n=game->jokers.count;if(n)game->owned_cursor=(game->owned_cursor+n+(1))%n;game->feedback=0;return;}
    if(game->screen == SCREEN_SHOP) {
        game_shop_right(game);
        return;
    }

    if(game->screen != SCREEN_BLIND || game->round_state != ROUND_PLAYING)
        return;

    if(game->scoring.phase != SCORE_IDLE)
        return;

    game->cursor++;

    if(game->cursor >= HAND_SIZE)
        game->cursor = 0;
}

void game_toggle_card(Game *game) {
    if(game->screen==SCREEN_SETUP){game_open_seed(game);return;}
    if(game->screen==SCREEN_SEED){game_start_config(game,game->seed,game->origin,game->difficulty);return;}
    if(game->screen==SCREEN_VICTORY){if(!game->run_finished)enter_shop(game);return;}
    if(game->screen==SCREEN_COLLECTION)return;
    if(game->screen==SCREEN_TRACE){if(game->trace_phase==3)game_trace_start(game);return;}
    if(game->screen == SCREEN_MENU) {
        switch(game->menu_cursor) {
            case 0:
                game->screen=SCREEN_SETUP;game->setup_cursor=0;
                break;

            case 2:
                game->screen =
                    SCREEN_OPTIONS;
                break;

            case 3:
                game->screen = SCREEN_COLLECTION;break;
            case 4:
                game->screen =
                    SCREEN_CREDITS;
                break;

            default:
                break;
        }

        return;
    }

    if(game->screen == SCREEN_OPTIONS ||
       game->screen == SCREEN_CREDITS) {
        return;
    }

    if(game->screen == SCREEN_SHOP) {
        game_shop_buy(game);
        return;
    }

    if(game->screen != SCREEN_BLIND || game->round_state != ROUND_PLAYING)
        return;

    if(game->scoring.phase != SCORE_IDLE)
        return;

    Card *card =
        &game->hand[game->cursor];

    if(card->selected) {
        card->selected = 0;
        game->selected_count--;
    }
    else if(game->selected_count < MAX_SELECTED) {
        card->selected = 1;
        game->selected_count++;
    }
}

void game_discard(Game *game) {
    if(game->screen==SCREEN_COLLECTION){game->collection_page=1-game->collection_page;return;}
    if(game->screen==SCREEN_SEED){game->seed=run_random_seed();return;}
    if(game->screen!=SCREEN_BLIND && game->screen!=SCREEN_SHOP)return;
    if(game->screen == SCREEN_SHOP) {
        game_shop_reroll(game);
        return;
    }

    if(game->screen != SCREEN_BLIND || game->round_state != ROUND_PLAYING)
        return;

    if(game->scoring.phase != SCORE_IDLE)
        return;

    if(game->selected_count == 0)
        return;

    if(game->discards_left <= 0)
        return;

    clear_result(game);

    replace_selected(game);

    game->discards_left--;
}

static PokerResult evaluate_base(const Game *g){
 PokerResult r=poker_evaluate(g->hand);
 if(r.hand==HAND_NONE)return r;
 int eclipse=g->blind_type==BLIND_BOSS&&g->boss==6;
 int level=eclipse?1:g->hand_level[r.hand];if(level<1)level=1;
 r.chips+=origins[g->origin].chip+(level-1)*12;
 r.mult+=origins[g->origin].mult+(level-1);
 for(int i=0;i<HAND_SIZE;i++)if(r.scoring[i]){
    Card c=g->hand[i];int raw=c.rank==14?11:c.rank>=10?10:c.rank;
    if(g->blind_type==BLIND_BOSS&&((g->boss==1&&c.rank>=11&&c.rank<=13)||(g->boss==3&&c.suit==SUIT_HEARTS))){r.chips-=raw;r.card_chips[i]=0;}
    else if(!eclipse){r.chips+=g->rank_bonus[c.rank];r.card_chips[i]+=g->rank_bonus[c.rank];}
 }
 if(g->blind_type==BLIND_BOSS&&g->boss==2&&g->hand_pattern[r.hand])r.mult=(r.mult+1)/2;
 r.gain=score_product(r.chips,r.mult);return r;
}
static JokerContext joker_context(const Game *g){return (JokerContext){g->money,g->hands_left,g->discards_left,g->ante,g->blind_type==BLIND_BOSS,g->blind_hands==0,game_upgrade_count(g)};}
PokerResult game_preview(const Game *g){PokerResult r=evaluate_base(g);if(r.hand!=HAND_NONE){JokerState j=g->jokers;JokerContext c=joker_context(g);joker_apply_context(&j,g->hand,&r,&c);}return r;}
void game_sort(Game *g){
 if(g->screen!=SCREEN_BLIND||g->round_state!=ROUND_PLAYING||g->scoring.phase!=SCORE_IDLE)return;
 g->sort_suit=!g->sort_suit;if(!g->sort_suit){hand_sort_by_rank(g->hand);return;}
 for(int i=0;i<HAND_SIZE;i++)for(int j=i+1;j<HAND_SIZE;j++)if(g->hand[j].suit<g->hand[i].suit||(g->hand[j].suit==g->hand[i].suit&&g->hand[j].rank<g->hand[i].rank)){Card c=g->hand[i];g->hand[i]=g->hand[j];g->hand[j]=c;}
}
void game_aux(Game *g){if(g->screen==SCREEN_BLIND)game_sort(g);else if(g->screen==SCREEN_SHOP){if(g->cache_open)return;g->shop_tab=(g->shop_tab+1)%4;g->feedback=0;}}
void game_play(Game *game) {
    if(game->screen==SCREEN_COLLECTION){game_trace_start(game);return;}
    /*
     * Y is not used on the title screen.
     */
    if(game->screen != SCREEN_BLIND && game->screen != SCREEN_SHOP) {
        return;
    }

    /*
     * Blind Select uses A to confirm.
     * Y remains reserved for PLAY / NEXT during gameplay.
     */
    if(game->screen == SCREEN_BLIND_SELECT) {
        return;
    }

    if(game->screen == SCREEN_OPTIONS ||
       game->screen == SCREEN_CREDITS) {
        return;
    }

    /*
       Y in the shop:
       leave shop and begin next blind.
    */
    if(game->screen == SCREEN_SHOP) {
        game_shop_next_blind(game);
        return;
    }

    /*
       Player acknowledged successful blind.
       Award money and open the shop.
    */
    if(game->round_state == ROUND_CLEARED) {
        if(game->blind_type==BLIND_BOSS&&(game->ante==MISSION_ANTE||game->ante==MAX_ANTE)){game->run_won=1;game->run_finished=game->ante==MAX_ANTE;game->screen=SCREEN_VICTORY;return;}
        enter_shop(game);
        return;
    }

    /*
       Losing any blind kills the entire run.
    */
    if(game->round_state == ROUND_FAILED) {
        game->screen=SCREEN_SETUP;game->setup_cursor=0;
        return;
    }

    if(game->selected_count == 0)
        return;

    if(game->hands_left <= 0)
        return;

    if(game->scoring.phase != SCORE_IDLE)
        return;

    /*
       First evaluate pure poker.
    */
    PokerResult base_result =
        evaluate_base(game);

    /*
       Copy it and apply Jokers to obtain the
       eventual final result.
    */
    game->last_result =
        base_result;

    JokerContext context=joker_context(game);
    joker_apply_context(
        &game->jokers,
        game->hand,
        &game->last_result,&context
    );

    /*
       Do NOT add score yet.
       Begin animated scoring sequence.
    */
    scoring_begin(
        &game->scoring,
        game->hand,
        &game->jokers,
        &base_result,
        &game->last_result
    );
}

void game_update(Game *game) {
    if(game->screen==SCREEN_TRACE){trace_update(game);return;}
    if(game->screen == SCREEN_MENU) {
        game->menu_frame++;

        if(game->menu_frame >= 120)
            game->menu_frame = 0;

        return;
    }

    if(game->screen != SCREEN_BLIND)
        return;

    if(game->scoring.phase == SCORE_IDLE)
        return;

    if(game->scoring.phase == SCORE_FINISHED &&
       game->scoring.finished) {

        /*
           Animation is complete.
           NOW transfer points into blind score.
        */
        game->score=score_add(game->score,game->scoring.pending_gain);
        if(game->scoring.pending_gain>game->best_hand)game->best_hand=game->scoring.pending_gain;
        game->hand_count++;game->blind_hands++;game->hand_pattern[game->last_result.hand]++;

        game->hands_left--;

        replace_selected(game);

        scoring_init(
            &game->scoring
        );

        if(game->score >= game->blind_target) {
            game->round_state =
                ROUND_CLEARED;
            if(game->blind_type==BLIND_BOSS&&game->ante>=MISSION_ANTE)game->run_won=1;

            /*
               Blind is over.
               Gameplay remains frozen until START.
            */
            scoring_init(
                &game->scoring
            );
        }
        else if(game->hands_left <= 0) {
            game->round_state = ROUND_FAILED;game->run_finished=1;

            /*
               Run is dead.
               Completely stop the scoring/gameplay state.
            */
            scoring_init(
                &game->scoring
            );

            game->selected_count = 0;

            for(int i = 0; i < HAND_SIZE; i++)
                game->hand[i].selected = 0;
        }

        return;
    }

    scoring_update(
        &game->scoring,
        &game->jokers
    );
}

void game_back(Game *game) {
    if(game->screen==SCREEN_TRACE){game->screen=SCREEN_COLLECTION;return;}
    if(game->screen==SCREEN_SEED){game->screen=SCREEN_SETUP;return;}
    if(game->screen==SCREEN_BLIND){if(game->round_state==ROUND_FAILED){game_init(game);return;}game_sort(game);return;}
    if(game->screen==SCREEN_SHOP){game_aux(game);return;}
    if(game->screen == SCREEN_OPTIONS ||
       game->screen == SCREEN_CREDITS || game->screen==SCREEN_SETUP || game->screen==SCREEN_COLLECTION) {

        game->screen = SCREEN_MENU;
        return;
    }
}

void game_shop_left(Game *game) {
    if(game->screen != SCREEN_SHOP)
        return;

    game->shop.cursor--;

    if(game->shop.cursor < 0)
        game->shop.cursor =
            SHOP_SIZE - 1;
}

void game_shop_right(Game *game) {
    if(game->screen != SCREEN_SHOP)
        return;

    game->shop.cursor++;

    if(game->shop.cursor >= SHOP_SIZE)
        game->shop.cursor = 0;
}

void game_shop_buy(Game *game) {
    if(game->screen != SCREEN_SHOP)
        return;

    if(game->shop_tab==3){
        if(!game->cache_open){
            if(game->cache_bought||game->money<6){game->feedback=1;return;}
            game->money-=6;game->cache_open=1;game->cache_bought=1;game->cache_cursor=0;
            game->cache_hand=1+run_rng_shop(HAND_STRAIGHT_FLUSH);game->cache_rank=2+run_rng_shop(13);game->cache_joker=1+run_rng_shop(JOKER_COUNT-1);game->feedback=0;return;
        }
        int i=game->cache_cursor;
        if(i==0){if(game->hand_level[game->cache_hand]>=MAX_HAND_LEVEL)game->money+=3;else game->hand_level[game->cache_hand]++;}
        else if(i==1){if(game->rank_bonus[game->cache_rank]>=MAX_UPGRADE*5)game->money+=3;else game->rank_bonus[game->cache_rank]+=5;}
        else {if(!joker_add(&game->jokers,game->cache_joker)){game->money+=3;}}
        game->cache_open=0;game->feedback=2;return;
    }
    if(game->shop_tab==1){buy_upgrade(game);return;}
    if(game->shop_tab==2){int p=game_sell_price(game);if(p&&joker_remove(&game->jokers,game->owned_cursor)){game->money+=p;game->owned_cursor=0;game->feedback=3;}return;}
    ShopOffer *offer =
        &game->shop.offers[
            game->shop.cursor
        ];

    if(offer->sold){game->feedback=1;return;}

    if(game->money < offer->price){game->feedback=1;return;}

    if(game->jokers.count >= MAX_JOKERS){game->feedback=1;return;}

    if(!joker_add(
        &game->jokers,
        offer->joker
    )) {
        return;
    }

    game->money -=
        offer->price;

    offer->sold = 1;game->feedback=2;
}

void game_shop_reroll(Game *game) {
    if(game->screen != SCREEN_SHOP||game->cache_open)
        return;

    int cost =
        game->shop.reroll_cost;

    if(game->money < cost)
        return;

    game->money -= cost;

    shop_reroll(
        &game->shop
    );upgrade_generate(game);game->feedback=0;
}

void game_blind_select_confirm(Game *game) {
    if(game->screen != SCREEN_BLIND_SELECT)
        return;

    start_blind(game);
}


void game_shop_next_blind(Game *game) {
    if(game->screen != SCREEN_SHOP||game->cache_open)
        return;

    advance_blind(game);

    game->blind_target =
        run_target(game->ante,game->blind_type,game->difficulty,game->boss);

    game->screen =
        SCREEN_BLIND_SELECT;
}

void game_open_seed(Game *g){g->screen=SCREEN_SEED;g->seed=run_random_seed();g->seed_cursor=0;}
void game_seed_move(Game *g,int delta){if(g->screen==SCREEN_SEED)g->seed_cursor=(g->seed_cursor+delta+8)%8;}
void game_seed_adjust(Game *g,int delta){
    if(g->screen!=SCREEN_SEED)return;
    unsigned shift=(unsigned)(7-g->seed_cursor)*4;
    unsigned n=(g->seed>>shift)&15u;
    g->seed=(g->seed&~(15u<<shift))|(((n+delta+16)&15u)<<shift);
}
