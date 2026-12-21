#include "lcd.h"
#include "profile.h"
#include "deluxe.h"
#include "audio.h"
#include <stdio.h>
#include <string.h>
/* 3x5 original bitmap font: one packed 15-bit glyph per character. */
static const unsigned short glyphs[36]={
 0x7b6f,0x2c97,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7292,0x7bef,0x7bcf,0x2bed,0x6bae,0x7927,0x6b6e,0x79a7,0x79a4,0x796f,0x5bed,0x7497,0x126f,0x5bad,0x4927,0x5fed,0x6b6d,0x2b6a,0x6ba4,0x2b7b,0x6bad,0x79cf,0x7492,0x5b6f,0x5b6a,0x5bfd,0x5aad,0x5a92,0x72a7};
static void px(uint8_t *b,int x,int y){if(x>=0&&x<48&&y>=0&&y<32)b[y*6+x/8]|=0x80>>(x&7);}
static void rect(uint8_t *b,int x,int y,int w,int h){for(int j=0;j<h;j++)for(int i=0;i<w;i++)px(b,x+i,y+j);}
static void chr(uint8_t*b,int x,int y,char c){
 unsigned a=c>='0'&&c<='9'?glyphs[c-'0']:c>='A'&&c<='Z'?glyphs[10+c-'A']:c=='-'?0x01c0:c=='/'?0x12a4:c=='$'?0x2ba6:c=='+'?0x05d0:c==':'?0x0410:c=='!'?0x2490:0;
 for(int j=0;j<5;j++)for(int i=0;i<3;i++)if(a&(1<<(14-j*3-i)))px(b,x+i,y+j);
}
static void txt(uint8_t*b,int x,int y,const char*s){for(;*s&&x<48;s++,x+=4)chr(b,x,y,*s);}
static void mid(uint8_t*b,int y,const char*s){int x=(48-(int)strlen(s)*4+1)/2;txt(b,x<0?0:x,y,s);}
static void face(uint8_t*b,int x,int y,int happy){
 static const uint8_t art[]={0x3c,0x42,0xa5,0x81,0xa5,0x99,0x42,0x3c};
 for(int j=0;j<8;j++)for(int i=0;i<8;i++)if(art[j]&(128>>i))px(b,x+i,y+j);
 if(!happy){rect(b,x+2,y+5,4,1);}
}
static void num(char *s,size_t n,int v){
 if(v>=1000000)snprintf(s,n,"%dM",v/1000000);
 else if(v>=10000)snprintf(s,n,"%dK",v/1000);
 else snprintf(s,n,"%d",v);
}
void lcd_render(const Game*g,int paused,const char*status,uint8_t b[192]){
 char s[32],a[12],t[12];memset(b,0,192);
 if(paused){
  if(deluxe_panel==1){int n=0;for(int suit=0;suit<4;suit++)for(int rank=2;rank<=14;rank++)n+=deluxe_remaining(g,suit,rank);mid(b,1,"DECK");snprintf(s,sizeof s,"%d CARDS",n);mid(b,12,s);mid(b,25,"B RESUME");return;}
  if(deluxe_panel==2){mid(b,1,"JOKERS");snprintf(s,sizeof s,"%d/%d OWNED",g->jokers.count,MAX_JOKERS);mid(b,10,s);if(g->jokers.count){snprintf(s,sizeof s,"SLOT %d",deluxe_cursor+1);mid(b,19,s);}mid(b,26,"A/X MOVE");return;}
  if(deluxe_panel==3){mid(b,1,"JUKEBOX");mid(b,10,audio_disc_state()==2?"CD STREAM":audio_disc_state()==1?"BUFFERING":"DEBUG LOOP");snprintf(s,sizeof s,"TRACK %02d",audio_track_index()+1);mid(b,19,s);mid(b,26,"A NEXT");return;}
  if(deluxe_panel==4){mid(b,1,"SETTINGS");snprintf(s,sizeof s,"SPEED X%d",deluxe_speed);mid(b,10,s);mid(b,19,deluxe_shake?"SHAKE ON":"SHAKE OFF");mid(b,26,"A CHANGE");return;}
  mid(b,1,"PAUSED");snprintf(s,sizeof s,"%08lX",(unsigned long)g->seed);mid(b,9,s);mid(b,18,status&&strstr(status,"SAVED")?"VMU SAVED":status&&strstr(status,"FAILED")?"SAVE FAILED":"X SAVE");mid(b,26,"Y SAVE MENU");return;
 }
 switch(g->screen){
 case SCREEN_MENU:mid(b,1,"DREAMLATRO");rect(b,1,7,46,1);face(b,20,10,1);mid(b,22,g->menu_cursor==0?"NEW RUN":g->menu_cursor==1?"CONTINUE":g->menu_cursor==2?"OPTIONS":g->menu_cursor==3?"COLLECTION":"CREDITS");return;
 case SCREEN_SEED:mid(b,1,"RUN SEED");snprintf(s,sizeof s,"%08lX",(unsigned long)g->seed);mid(b,11,s);rect(b,8+4*g->seed_cursor,17,3,1);mid(b,24,"X RANDOM");return;
 case SCREEN_SETUP:mid(b,1,"ORIGIN");mid(b,10,origins[g->origin].name);mid(b,19,difficulty_names[g->difficulty]);mid(b,26,"A NEXT");return;
 case SCREEN_TRACE:mid(b,0,"SIGNAL TRACE");snprintf(s,sizeof s,"LEVEL %d",g->trace_len);mid(b,8,s);if(g->trace_phase==0){const char *dirs[]={"UP","RIGHT","DOWN","LEFT"};mid(b,19,dirs[g->trace_seq[g->trace_pos]]);}else if(g->trace_phase==2){mid(b,18,"REPEAT");snprintf(s,sizeof s,"%d/%d",g->trace_pos,g->trace_len);mid(b,26,s);}else if(g->trace_phase==3)mid(b,20,"A RETRY");return;
 case SCREEN_COLLECTION:mid(b,1,g->collection_page?"AWARDS":"COLLECTION");snprintf(s,sizeof s,"%d/50",profile_count());mid(b,11,s);snprintf(s,sizeof s,"JOKER %d",g->collection_cursor+1);mid(b,24,s);return;
 case SCREEN_VICTORY:mid(b,1,"MISSION WON");face(b,20,10,1);mid(b,24,g->run_finished?"B MENU":"A ENDLESS");return;
 case SCREEN_OPTIONS:mid(b,4,"OPTIONS");mid(b,17,"AUDIO");return;
 case SCREEN_CREDITS:mid(b,4,"DREAMLATRO");mid(b,18,"MATEUSZ");return;
 case SCREEN_BLIND_SELECT:snprintf(s,sizeof s,"ANTE %d",g->ante);mid(b,1,s);mid(b,9,g->blind_type==BLIND_BOSS?"BOSS BLIND":g->blind_type==BLIND_BIG?"BIG BLIND":"SMALL BLIND");num(a,sizeof a,g->blind_target);mid(b,17,a);mid(b,26,"A START");return;
 case SCREEN_SHOP:snprintf(s,sizeof s,"SHOP $%d",g->money);mid(b,1,s);snprintf(s,sizeof s,"JOKERS %d/5",g->jokers.count);mid(b,9,s);if(g->shop_tab==3)snprintf(s,sizeof s,g->cache_open?"PICK %d/3":"CACHE $6",g->cache_cursor+1);else if(g->shop_tab==1)snprintf(s,sizeof s,"LAB %d $%d",g->shop.cursor+1,game_upgrade_price(g,g->shop.cursor));else if(g->shop_tab==2)snprintf(s,sizeof s,"SELL $%d",game_sell_price(g));else snprintf(s,sizeof s,"ITEM %d $%d",g->shop.cursor+1,g->shop.offers[g->shop.cursor].price);mid(b,17,s);mid(b,26,g->shop_tab==3?"A CLAIM":g->shop_tab==2?"A SELL":g->shop_tab==1?"A UPGRADE":g->shop.offers[g->shop.cursor].sold?"SOLD":"A BUY Y NEXT");return;
 default:break;
 }
 if(g->round_state!=ROUND_PLAYING){mid(b,1,g->round_state==ROUND_CLEARED?"BLIND CLEAR":"RUN OVER");face(b,20,9,g->round_state==ROUND_CLEARED);num(a,sizeof a,g->score);mid(b,19,a);mid(b,26,g->round_state==ROUND_CLEARED?"Y SHOP":"Y NEW RUN");return;}
 if(g->scoring.phase!=SCORE_IDLE){num(a,sizeof a,g->scoring.display_chips);num(t,sizeof t,g->scoring.display_mult);snprintf(s,sizeof s,"%s X %s",a,t);mid(b,1,s);mid(b,10,g->scoring.phase==SCORE_JOKER?"JOKER BONUS":"SCORING");num(a,sizeof a,g->scoring.display_gain);snprintf(s,sizeof s,"+%s",a);mid(b,22,s);return;}
 num(a,sizeof a,g->score);num(t,sizeof t,g->blind_target);snprintf(s,sizeof s,"%s/%s",a,t);mid(b,0,s);
 rect(b,0,7,48,1);rect(b,0,11,48,1);rect(b,0,8,1,3);rect(b,47,8,1,3);
 int fill=g->blind_target>0?(int)((int64_t)g->score*46/g->blind_target):0;if(fill>46)fill=46;if(fill>0)rect(b,1,8,fill,3);
 snprintf(s,sizeof s,"H%d D%d $%d",g->hands_left,g->discards_left,g->money);mid(b,14,s);
 for(int i=0;i<8;i++){int x=i*6+1;int rank=g->hand[i].rank;char c=rank<2||rank>14?'-':rank<10?(char)('0'+rank):"TJQKA"[rank-10];chr(b,x,23,c);if(g->hand[i].selected)rect(b,x,29,3,1);if(g->cursor==i)rect(b,x-1,31,5,1);}
}
