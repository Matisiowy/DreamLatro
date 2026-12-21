/* Host model: checks list contract, vertex bounds, depth order, VRAM lifetime.
 * It is NOT the Dreamcast SDK or emulator. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dc/pvr.h"
#include "renderer.h"
#include "texture.h"
#include "audio.h"
#include "save.h"
#include "lcd.h"
#include "profile.h"
#include "deluxe.h"
#include "music_ring.h"
extern int mock_save_fail;
void mock_save_corrupt(int slot);
void mock_audio_report(void);
static int scene,list=-1,strip,frames,quads,peak_quads,headers;
static float lastz,strip_z;
static FILE *trace;
static int active_page;
static pvr_vertex_t first;
extern uint8_t cards_atlas_dt[], jokers_atlas_dt[], rework_menu_dt[], rework_ui_dt[], backdrop_dt[];
static size_t used,peak;
typedef struct{void *p;size_t n;int page;} Slot;
static Slot slots[8];
void pvr_init_defaults(void){}
void pvr_wait_ready(void){assert(!scene);}
void pvr_scene_begin(void){assert(!scene);scene=1;lastz=0;quads=0;headers=0;}
void pvr_scene_finish(void){assert(scene&&list==-1&&!strip&&quads>0&&quads<2048);scene=0;frames++;if(quads>peak_quads)peak_quads=quads;}
void pvr_list_begin(int l){assert(scene&&list==-1);list=l;}
void pvr_list_finish(void){assert(scene&&list!=-1&&!strip);list=-1;}
pvr_ptr_t pvr_mem_malloc(size_t n){
    assert(!scene);
    if(used+n>5*1024*1024)return NULL;
    for(int i=0;i<8;i++)if(!slots[i].p){slots[i]=(Slot){malloc(n),n,-1};assert(slots[i].p);used+=n;if(used>peak)peak=used;return slots[i].p;}
    return NULL;
}
void pvr_mem_free(pvr_ptr_t p){assert(!scene);for(int i=0;i<8;i++)if(slots[i].p==p){used-=slots[i].n;free(p);slots[i]=(Slot){0};return;}assert(0);}
void pvr_txr_load(const void *src,pvr_ptr_t dst,size_t n){
    assert(!scene);memcpy(dst,src,n);
    const uint8_t *sources[]={rework_ui_dt,cards_atlas_dt,jokers_atlas_dt,rework_menu_dt,backdrop_dt};
    for(int i=0;i<8;i++)if(slots[i].p==dst)for(int j=0;j<5;j++)if(src==sources[j]+32)slots[i].page=j;
}
void pvr_poly_cxt_txr(pvr_poly_cxt_t *c,int l,int fmt,unsigned w,unsigned h,pvr_ptr_t p,int filter){
    (void)fmt;(void)filter;assert(l==PVR_LIST_TR_POLY&&p);memset(c,0,sizeof(*c));c->address=(uintptr_t)p;c->w=w;c->h=h;
}
void pvr_poly_compile(pvr_poly_hdr_t *h,pvr_poly_cxt_t *c){memset(h,0,sizeof(*h));h->cmd=0x80000000;h->address=c->address;h->w=c->w;h->h=c->h;assert(c->txr.env==PVR_TXRENV_MODULATEALPHA);}
void pvr_prim(const void *data,size_t n){
    assert(scene&&list==PVR_LIST_TR_POLY);
    unsigned cmd=*(const unsigned*)data;
    if(cmd==0x80000000){assert(!strip&&n==sizeof(pvr_poly_hdr_t));headers++;active_page=-1;
        const pvr_poly_hdr_t *h=data;
        for(int i=0;i<8;i++)if((uintptr_t)slots[i].p==h->address)active_page=slots[i].page;
        assert(active_page>=0);return;}
    assert(headers&&n==sizeof(pvr_vertex_t));
    const pvr_vertex_t *v=data;
    assert(isfinite(v->x)&&isfinite(v->y)&&v->x>=0&&v->x<=640&&v->y>=0&&v->y<=480);
    assert(v->u>=0&&v->u<=1&&v->v>=0&&v->v<=1);
    if(!strip){assert(v->z>lastz);strip_z=v->z;first=*v;}else assert(v->z==strip_z);
    strip++;
    if(cmd==PVR_CMD_VERTEX_EOL){assert(strip==4);strip=0;lastz=v->z;quads++;
        if(trace)fprintf(trace,"%d,%d,%.4f,%.4f,%.4f,%.4f,%.8f,%.8f,%.8f,%.8f,%08x\n",
             frames,active_page,first.x,first.y,v->x,v->y,first.u,first.v,v->u,v->v,first.argb);
    }
    else assert(cmd==PVR_CMD_VERTEX&&strip<4);
}
static void lcd_dump(const char *name,const Game *g,int paused){
    const char *dir=getenv("DREAMLATRO_LCD");if(!dir)return;
    char path[256];snprintf(path,sizeof path,"%s/%s.pbm",dir,name);
    FILE *f=fopen(path,"wb");assert(f);uint8_t b[192];lcd_render(g,paused,"VMU SAVED",b);fprintf(f,"P4\n48 32\n");fwrite(b,1,192,f);fclose(f);
}
static void deluxe_test(void){
 static MusicRing ring;static unsigned char in[MUSIC_RING_CAP],out[MUSIC_RING_CAP];for(unsigned i=0;i<MUSIC_RING_CAP;i++)in[i]=(unsigned char)(i*13+i/251);
 music_ring_reset(&ring);assert(music_ring_write(&ring,in,sizeof in)==sizeof in);assert(music_ring_read(&ring,out,123456)==123456);assert(!memcmp(in,out,123456));assert(music_ring_write(&ring,in,123456)==123456);assert(music_ring_read(&ring,out,sizeof out)==sizeof out);assert(!memcmp(out,in+123456,sizeof in-123456));assert(!memcmp(out+sizeof in-123456,in,123456));assert(!ring.used);
 Game g;game_init(&g);game_start_seeded(&g,123);game_blind_select_confirm(&g);
 int n=0;for(int s=0;s<4;s++)for(int r=2;r<=14;r++)n+=deluxe_remaining(&g,s,r);assert(n==52-g.deck.position);
 joker_add(&g.jokers,JOKER_BASIC);joker_add(&g.jokers,JOKER_GREEDY);deluxe_open();deluxe_cycle(1);deluxe_cycle(1);deluxe_move(&g,1);deluxe_action(&g);assert(g.jokers.slots[0].type==JOKER_GREEDY);deluxe_alt(&g);assert(g.jokers.slots[0].type==JOKER_BASIC);
 RunSave snap;assert(save_encode(&snap,&g,4));
 session_paused=1;for(int p=0;p<5;p++){deluxe_panel=p;deluxe_cursor=0;renderer_draw(&g);uint8_t lcd[192];lcd_render(&g,1,"VMU SAVED",lcd);}session_paused=0;deluxe_open();
 game_toggle_card(&g);game_play(&g);int goal=g.scoring.pending_gain;deluxe_speed=4;for(int i=0;i<500&&g.scoring.phase!=SCORE_IDLE;i++)deluxe_update(&g);assert(g.scoring.phase==SCORE_IDLE&&g.score==goal);deluxe_speed=1;
 puts("PASS: ring wrap, deck inspector, Joker order, pause tabs + LCD, x4 score consistency");
}
static void session_test(void){
    Game a,b,c;RunRng r;RunSave snap;
    game_init(&a);game_start_seeded(&a,0x76543210);assert(save_encode(&snap,&a,1));
    game_blind_select_confirm(&a);game_start_seeded(&b,0x76543210);game_blind_select_confirm(&b);
    assert(!memcmp(&a.deck,&b.deck,sizeof a.deck));assert(!memcmp(a.hand,b.hand,sizeof a.hand));
    Shop s1,s2;shop_generate(&s1);run_rng_seed(a.seed);shop_generate(&s2);assert(!memcmp(&s1,&s2,sizeof s1));
    game_toggle_card(&b);game_discard(&b);assert(save_encode(&snap,&b,2));assert(save_decode(&snap,&c,&r));assert(!memcmp(&b,&c,sizeof b));assert(!memcmp(&r,&snap.rng,sizeof r));
    snap.crc^=1;assert(!save_decode(&snap,&c,&r));
    save_init();assert(!save_available());assert(save_now(&b));assert(save_available());
    Game saved=b;RunRng saved_rng=run_rng_state();
    game_toggle_card(&b);game_discard(&b);mock_save_fail=1;assert(!save_now(&b));mock_save_fail=0;
    game_init(&c);assert(save_continue(&c));assert(!memcmp(&c,&saved,sizeof c));RunRng loaded=run_rng_state();assert(!memcmp(&loaded,&saved_rng,sizeof loaded));
    game_toggle_card(&c);game_discard(&c);assert(!memcmp(c.hand,b.hand,sizeof c.hand));assert(save_now(&c));
    mock_save_corrupt(1);assert(save_continue(&c));assert(!memcmp(&c,&saved,sizeof c));
    c.round_state=ROUND_FAILED;assert(save_now(&c));assert(!save_available());assert(!save_continue(&c));
    c=saved;lcd_dump("gameplay",&c,0);lcd_dump("pause",&c,1);c.round_state=ROUND_CLEARED;lcd_dump("clear",&c,0);
    c.screen=SCREEN_SHOP;shop_generate(&c.shop);lcd_dump("shop",&c,0);game_open_seed(&c);lcd_dump("seed",&c,0);
    puts("PASS: seed reproducibility, independent RNG, checkpoint codec, failed write rollback, corrupt slot fallback, terminal save");
}
static void unique_hand(const Game *g){for(int i=0;i<HAND_SIZE;i++)for(int j=i+1;j<HAND_SIZE;j++)assert(g->hand[i].rank!=g->hand[j].rank||g->hand[i].suit!=g->hand[j].suit);}
static int best_mask(Game *g){int best=-1,mask=0;
 for(int m=1;m<256;m++){int n=0;for(int i=0;i<8;i++){g->hand[i].selected=(m>>i)&1;n+=g->hand[i].selected;}if(n>5)continue;g->selected_count=n;int v=game_preview(g).gain;if(v>best){best=v;mask=m;}}
 int n=0;for(int i=0;i<8;i++){g->hand[i].selected=(mask>>i)&1;n+=g->hand[i].selected;}g->selected_count=n;return best;
}
static void finish_scoring(Game *g){int count=0;while(g->scoring.phase!=SCORE_IDLE&&count++<500)game_update(g);assert(g->scoring.phase==SCORE_IDLE);}
static void expansion_test(void){
 Game g;RunSave snap;RunRng rng;assert(JOKER_COUNT==51);
 for(int origin=0;origin<ORIGIN_COUNT;origin++)for(int d=0;d<DIFFICULTY_COUNT;d++){game_start_config(&g,777,origin,d);assert(save_encode(&snap,&g,1));game_blind_select_confirm(&g);assert(g.hands_left==origins[origin].hands&&g.discards_left==origins[origin].discards);unique_hand(&g);assert(save_encode(&snap,&g,2));}
 game_start_config(&g,123,0,0);game_blind_select_confirm(&g);
 for(int i=0;i<120;i++){g.discards_left=7;for(int k=0;k<8;k++)g.hand[k].selected=k<5;g.selected_count=5;game_discard(&g);unique_hand(&g);}
 for(int t=1;t<JOKER_COUNT;t++){
  joker_state_init(&g.jokers);assert(joker_add(&g.jokers,t));best_mask(&g);PokerResult r=game_preview(&g);game_play(&g);assert(g.scoring.pending_gain==r.gain);finish_scoring(&g);g.round_state=ROUND_PLAYING;g.hands_left=4;g.blind_hands=0;g.score=0;g.blind_target=1000000;
 }
 g.round_state=ROUND_CLEARED;game_play(&g);assert(g.screen==SCREEN_SHOP);g.money=100;
 int cost=g.shop.reroll_cost;game_shop_reroll(&g);assert(g.shop.reroll_cost==cost+1);
 g.shop_tab=1;g.shop.cursor=0;int lv=g.hand_level[g.upgrade_hand];game_shop_buy(&g);assert(g.hand_level[g.upgrade_hand]==lv+1&&g.upgrade_sold[0]);int cash=g.money;game_shop_buy(&g);assert(g.money==cash);
 g.shop.cursor=1;game_shop_buy(&g);assert(g.rank_bonus[g.upgrade_rank]>=5);
 g.shop.cursor=2;game_shop_buy(&g);assert(game_upgrade_count(&g)>=3);
 g.shop_tab=2;g.owned_cursor=0;int n=g.jokers.count;game_shop_buy(&g);assert(g.jokers.count==n-1);
 g.shop_tab=3;g.money=100;game_shop_buy(&g);assert(g.cache_open&&g.cache_bought&&g.money==94);assert(save_encode(&snap,&g,2));
 game_shop_next_blind(&g);assert(g.screen==SCREEN_SHOP);g.cache_cursor=2;game_shop_buy(&g);assert(!g.cache_open);int cash2=g.money;game_shop_buy(&g);assert(g.money==cash2);
 g.shop_tab=0;g.shop.cursor=0;game_shop_buy(&g);profile_tick(&g);assert(profile_seen(g.jokers.slots[0].type));assert(save_encode(&snap,&g,2));Game restored;assert(save_decode(&snap,&restored,&rng));assert(!memcmp(&g,&restored,sizeof g));
 profile_init();assert(profile_count()>=1);
 g.ante=8;g.blind_type=BLIND_BOSS;g.boss=7;g.screen=SCREEN_BLIND;g.round_state=ROUND_CLEARED;game_play(&g);assert(g.screen==SCREEN_VICTORY&&g.run_won&&!g.run_finished);profile_tick(&g);unsigned wins=profile_get()->wins;profile_tick(&g);assert(profile_get()->wins==wins);assert(save_encode(&snap,&g,3));game_toggle_card(&g);assert(g.screen==SCREEN_SHOP);game_shop_next_blind(&g);assert(g.ante==9);
 g.ante=MAX_ANTE;g.blind_type=BLIND_BOSS;g.screen=SCREEN_BLIND;g.round_state=ROUND_CLEARED;game_play(&g);assert(g.screen==SCREEN_VICTORY&&g.run_finished);
 game_trace_start(&g);while(g.trace_phase!=2)game_update(&g);game_trace_input(&g,g.trace_seq[0]);assert(g.trace_best==1&&g.trace_len==2);profile_tick(&g);profile_init();assert(profile_get()->trace_record==1);while(g.trace_phase!=2)game_update(&g);game_trace_input(&g,(g.trace_seq[0]+1)%4);assert(g.trace_phase==3);
 puts("PASS: cache choice/lock, VMU Trace game and record");
 puts("PASS: 32 origin/difficulty combos, 120 deck recycles, all 50 Joker scoring paths, shop upgrades/sell/reroll, collection persistence, victory/endless");
}
static void boss_test(void){
 Game g;game_start_config(&g,12,0,0);
 for(int b=0;b<BOSS_COUNT;b++){g.blind_type=BLIND_BOSS;g.boss=b;g.screen=SCREEN_BLIND_SELECT;game_blind_select_confirm(&g);
   assert(g.hands_left==4-(b==4));assert(g.discards_left==3-(b==0));
   for(int i=0;i<8;i++){g.hand[i]=(Card){i+2,SUIT_HEARTS,i<5};}g.selected_count=5;g.hand_level[HAND_STRAIGHT_FLUSH]=4;g.rank_bonus[2]=10;
   PokerResult r=game_preview(&g);assert(r.hand==HAND_STRAIGHT_FLUSH);if(b==3)assert(r.card_chips[0]==0);if(b==6)assert(r.card_chips[0]==2);if(b==2){g.hand_pattern[r.hand]=1;assert(game_preview(&g).mult<r.mult);}
   game_play(&g);int steps=0;while(g.scoring.phase!=SCORE_TOTAL&&steps++<500)game_update(&g);assert(g.scoring.phase==SCORE_TOTAL);assert(g.scoring.display_gain==g.scoring.pending_gain);finish_scoring(&g);
 }
 puts("PASS: eight boss paths, scoring preview and animated totals agree");
}
static void simulation(void){
 int wins=0,max_ante=0;
 for(unsigned seed=1;seed<=16;seed++){
  Game g;game_start_config(&g,seed,0,0);
  for(int round=0;round<24;round++){
   game_blind_select_confirm(&g);
   while(g.round_state==ROUND_PLAYING){
    int val=best_mask(&g);
    if(val<g.blind_target-g.score&&g.discards_left>0&&val<g.blind_target/(g.hands_left?g.hands_left:1)){
      for(int i=0;i<8;i++)g.hand[i].selected=!g.hand[i].selected;
      int n=0;for(int i=0;i<8;i++){if(g.hand[i].selected&&n<5)n++;else g.hand[i].selected=0;}g.selected_count=n;
      if(n){game_discard(&g);continue;}best_mask(&g);
    }
    game_play(&g);finish_scoring(&g);unique_hand(&g);
   }
   if(g.ante>max_ante)max_ante=g.ante;
   if(g.round_state==ROUND_FAILED)break;
   game_play(&g);if(g.screen==SCREEN_VICTORY){wins++;break;}
   g.shop_tab=0;
   for(int i=0;i<3;i++){g.shop.cursor=i;if(g.jokers.count<5)game_shop_buy(&g);}
   g.shop_tab=1;for(int i=0;i<3;i++){g.shop.cursor=i;if(g.money>10)game_shop_buy(&g);}
   game_shop_next_blind(&g);
  }
 }
 printf("Simulation: simple greedy agent completed %d/16 Cruise seeds; max ante %d (not a human balance test)\n",wins,max_ante);assert(max_ante>=3);
}
int main(void){
    const char *path=getenv("DREAMLATRO_TRACE");if(path){trace=fopen(path,"w");assert(trace);}
    srand(1234);Game g;renderer_init();audio_init();profile_init();session_test();deluxe_test();expansion_test();boss_test();simulation();game_init(&g);
    renderer_draw(&g);
    g.screen=SCREEN_OPTIONS;renderer_draw(&g);audio_option_adjust(-1);assert(audio_music_level()==30);audio_option_move(1);audio_option_adjust(1);assert(audio_sfx_level()==85);g.screen=SCREEN_CREDITS;renderer_draw(&g);
    g.screen=SCREEN_MENU;g.menu_cursor=0;game_toggle_card(&g);
    assert(g.screen==SCREEN_SETUP);renderer_draw(&g);game_toggle_card(&g);assert(g.screen==SCREEN_SEED);renderer_draw(&g);g.seed=0x1234abcd;game_toggle_card(&g);
    assert(g.screen==SCREEN_BLIND_SELECT);renderer_draw(&g);
    game_blind_select_confirm(&g);assert(g.screen==SCREEN_BLIND);renderer_draw(&g);session_paused=1;renderer_draw(&g);session_paused=0;
    game_toggle_card(&g);renderer_draw(&g);game_discard(&g);renderer_draw(&g);
    for(int i=0;i<30;i++){audio_poll();renderer_draw(&g);}
    joker_add(&g.jokers,JOKER_BASIC);
    game_toggle_card(&g);game_move_right(&g);game_toggle_card(&g);renderer_draw(&g);
    game_play(&g);
    for(int i=0;i<240;i++){game_update(&g);audio_poll();renderer_draw(&g);}
    g.screen=SCREEN_BLIND;g.round_state=ROUND_CLEARED;renderer_draw(&g);
    g.round_state=ROUND_FAILED;renderer_draw(&g);
    g.screen=SCREEN_BLIND;g.round_state=ROUND_CLEARED;game_play(&g);g.money=100;joker_add(&g.jokers,JOKER_BASIC);renderer_draw(&g);
    game_toggle_card(&g);renderer_draw(&g);
    g.shop.offers[1].sold=1;g.shop.cursor=1;renderer_draw(&g);g.shop_tab=1;renderer_draw(&g);g.shop_tab=2;renderer_draw(&g);g.shop_tab=3;renderer_draw(&g);game_shop_buy(&g);renderer_draw(&g);game_shop_buy(&g);
    game_shop_next_blind(&g);assert(g.screen==SCREEN_BLIND_SELECT);renderer_draw(&g);
    g.screen=SCREEN_COLLECTION;renderer_draw(&g);g.collection_page=1;renderer_draw(&g);g.collection_page=0;game_trace_start(&g);renderer_draw(&g);g.screen=SCREEN_VICTORY;renderer_draw(&g);g.screen=SCREEN_MENU;renderer_draw(&g);texture_shutdown();audio_shutdown();mock_audio_report();assert(used==0);
    if(trace)fclose(trace);
    printf("PASS: %d frames, peak %d quads, peak texture allocation %zu bytes, zero leaked bytes\n",frames,peak_quads,peak);
}
