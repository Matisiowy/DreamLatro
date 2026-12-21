#include "save.h"
#include <string.h>
#define MAGIC 0x31524c44u
int session_paused;
static RunSave latest;
static int slot=-1;
static const char *status="NO SAVE";
static uint32_t last_checkpoint;
static int have_checkpoint;
static uint32_t crc(const void *p,size_t n){
 const unsigned char *b=p;uint32_t c=~0u;
 while(n--){c^=*b++;for(int i=0;i<8;i++)c=(c>>1)^(0xedb88320u & (0u-(c&1u)));}
 return ~c;
}
static int valid_card(Card c){return c.rank>=2&&c.rank<=14&&c.suit>=0&&c.suit<=3&&(c.selected==0||c.selected==1);}
static int valid(const Game *g){
 if(g->screen!=SCREEN_BLIND_SELECT&&g->screen!=SCREEN_BLIND&&g->screen!=SCREEN_SHOP&&g->screen!=SCREEN_VICTORY)return 0;
 if(g->ante<1||g->ante>MAX_ANTE||g->blind_type<0||g->blind_type>2||g->blind_number<1||g->deck.position<0||g->deck.position>52||g->cursor<0||g->cursor>=HAND_SIZE||g->hands_left<0||g->hands_left>7||g->discards_left<0||g->discards_left>7||g->round_state<0||g->round_state>ROUND_FAILED||g->scoring.phase!=SCORE_IDLE||g->jokers.count<0||g->jokers.count>MAX_JOKERS||g->money<0||g->score<0||g->blind_target<=0||g->last_result.hand<0||g->last_result.hand>HAND_STRAIGHT_FLUSH)return 0;
 if(g->origin<0||g->origin>=ORIGIN_COUNT||g->difficulty<0||g->difficulty>=DIFFICULTY_COUNT||g->boss<0||g->boss>=BOSS_COUNT||g->shop_tab<0||g->shop_tab>3||g->owned_cursor<0||g->owned_cursor>=MAX_JOKERS||g->reserve_hands<0||g->reserve_hands>2||g->reserve_discards<0||g->reserve_discards>2||g->bank_bonus<0||g->bank_bonus>2||g->run_won<0||g->run_won>1||g->run_finished<0||g->run_finished>1||g->hand_count<0||g->best_hand<0||g->best_hand>SCORE_CAP||g->score>SCORE_CAP||g->blind_target>SCORE_CAP||g->money>1000000||g->hand_count>10000||g->blind_hands<0||g->blind_hands>7)return 0;
 for(int i=1;i<=HAND_STRAIGHT_FLUSH;i++)if(g->hand_level[i]<1||g->hand_level[i]>MAX_HAND_LEVEL)return 0;
 for(int i=2;i<=14;i++)if(g->rank_bonus[i]<0||g->rank_bonus[i]>MAX_UPGRADE*5||g->rank_bonus[i]%5)return 0;
 if(g->screen!=SCREEN_BLIND_SELECT){int selected=0;for(int i=0;i<8;i++){if(!valid_card(g->hand[i]))return 0;selected+=g->hand[i].selected;}if(selected!=g->selected_count||selected>MAX_SELECTED)return 0;}
 if(g->deck.position||g->screen!=SCREEN_BLIND_SELECT){uint64_t seen=0;for(int i=0;i<52;i++){Card c=g->deck.cards[i];if(!valid_card(c))return 0;uint64_t bit=1ull<<(c.suit*13+c.rank-2);if(seen&bit)return 0;seen|=bit;}}
 for(int i=0;i<MAX_JOKERS;i++){JokerType t=g->jokers.slots[i].type;if(i<g->jokers.count?(t<=JOKER_NONE||t>=JOKER_COUNT):t!=JOKER_NONE)return 0;}
 if(g->screen==SCREEN_SHOP){if(g->cache_open<0||g->cache_open>1||g->cache_bought<0||g->cache_bought>1||g->cache_cursor<0||g->cache_cursor>2)return 0;if(g->cache_open&&(!g->cache_bought||g->shop_tab!=3||g->cache_hand<1||g->cache_hand>HAND_STRAIGHT_FLUSH||g->cache_rank<2||g->cache_rank>14||g->cache_joker<1||g->cache_joker>=JOKER_COUNT))return 0;if(g->upgrade_hand<1||g->upgrade_hand>HAND_STRAIGHT_FLUSH||g->upgrade_rank<2||g->upgrade_rank>14||g->upgrade_perk<0||g->upgrade_perk>2)return 0;for(int i=0;i<3;i++)if(g->upgrade_sold[i]<0||g->upgrade_sold[i]>1)return 0;if(g->shop.cursor<0||g->shop.cursor>=SHOP_SIZE||g->shop.reroll_cost<0)return 0;for(int i=0;i<SHOP_SIZE;i++)if(g->shop.offers[i].joker<=JOKER_NONE||g->shop.offers[i].joker>=JOKER_COUNT||g->shop.offers[i].price<0)return 0;}
 return 1;
}
int save_encode(RunSave *out,const Game *g,uint32_t generation){
 if(!valid(g))return 0;
 memset(out,0,sizeof(*out));out->magic=MAGIC;out->version=1;out->size=sizeof(*out);out->generation=generation;out->game=*g;out->rng=run_rng_state();out->crc=crc(out,offsetof(RunSave,crc));return 1;
}
int save_decode(const RunSave *in,Game *g,RunRng *rng){
 if(in->magic!=MAGIC||in->version!=1||in->size!=sizeof(*in)||in->crc!=crc(in,offsetof(RunSave,crc))||!in->rng.deck||!in->rng.shop||!valid(&in->game))return 0;
 if(g)*g=in->game;
 if(rng)*rng=in->rng;
 return 1;
}
static void scan(void){
 slot=-1;memset(&latest,0,sizeof latest);
 if(!save_storage_present()){status="VMU MISSING";return;}
 for(int i=0;i<2;i++){RunSave s;if(save_storage_read(i,&s)&&save_decode(&s,0,0)&&(slot<0||(int32_t)(s.generation-latest.generation)>0)){latest=s;slot=i;}}
 status=save_available()?"CONTINUE READY":"NO SAVE";
}
void save_init(void){scan();have_checkpoint=0;session_paused=0;}
int save_available(void){return slot>=0&&!(latest.game.run_finished|| (latest.game.screen==SCREEN_BLIND&&latest.game.round_state==ROUND_FAILED));}
const char *save_status(void){return status;}
static uint32_t checkpoint(const Game *g){
 uint32_t fields[]={g->seed,g->screen,g->ante,g->blind_number,g->hands_left,g->discards_left,g->score,g->money,g->jokers.count,g->shop.reroll_cost,g->round_state,g->run_won,g->run_finished,game_upgrade_count(g),g->run_id,g->cache_open,g->cache_bought};
 uint32_t key=crc(fields,sizeof fields);
 for(int i=0;i<g->jokers.count;i++)key=key*16777619u^(uint32_t)g->jokers.slots[i].type;
 return key;
}
int save_now(const Game *g){
 if(!save_storage_present()){status="VMU MISSING";return 0;}
 scan();RunSave s,check;
 if(!save_encode(&s,g,slot<0?1:latest.generation+1)){status="NOT READY";return 0;}
 int next=slot==0?1:0;
 if(!save_storage_write(next,&s)||!save_storage_read(next,&check)||memcmp(&s,&check,sizeof s)||!save_decode(&check,0,0)){status="SAVE FAILED";return 0;}
 latest=check;slot=next;status="VMU SAVED";last_checkpoint=checkpoint(g);have_checkpoint=1;return 1;
}
void save_tick(const Game *g){
 if(g->screen==SCREEN_SEED||g->screen==SCREEN_SETUP){have_checkpoint=0;return;}
 if(!valid(g))return;
 uint32_t key=checkpoint(g);
 if(have_checkpoint&&key==last_checkpoint)return;
 last_checkpoint=key;have_checkpoint=1;save_now(g);
}
int save_continue(Game *g){
 scan();if(!save_available())return 0;
 RunRng r;if(!save_decode(&latest,g,&r))return 0;run_rng_restore(r);
 last_checkpoint=checkpoint(g);have_checkpoint=1;session_paused=0;status="VMU LOADED";return 1;
}
