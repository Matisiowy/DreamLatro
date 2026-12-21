#include "deluxe.h"
#include "audio.h"
int deluxe_panel,deluxe_cursor,deluxe_speed=1,deluxe_shake=1;
void deluxe_open(void){deluxe_panel=0;deluxe_cursor=0;}
void deluxe_cycle(int delta){deluxe_panel=(deluxe_panel+delta+5)%5;deluxe_cursor=0;audio_play(SFX_MOVE,128);}
void deluxe_move(const Game *g,int delta){
 if(deluxe_panel==2&&g->jokers.count){deluxe_cursor=(deluxe_cursor+delta+g->jokers.count)%g->jokers.count;}
 else if(deluxe_panel==3)audio_track_change(delta);
 else if(deluxe_panel==4)deluxe_cursor=(deluxe_cursor+delta+2)%2;
}
void deluxe_action(Game *g){
 if(deluxe_panel==2&&deluxe_cursor>0&&deluxe_cursor<g->jokers.count){
  Joker x=g->jokers.slots[deluxe_cursor];g->jokers.slots[deluxe_cursor]=g->jokers.slots[deluxe_cursor-1];g->jokers.slots[--deluxe_cursor]=x;joker_clear_triggers(&g->jokers);
 }else if(deluxe_panel==3)audio_track_change(1);
 else if(deluxe_panel==4){if(deluxe_cursor==0)deluxe_speed=deluxe_speed==4?1:deluxe_speed*2;else deluxe_shake=!deluxe_shake;}
}
void deluxe_alt(Game *g){
 if(deluxe_panel==2&&deluxe_cursor>=0&&deluxe_cursor+1<g->jokers.count){
  Joker x=g->jokers.slots[deluxe_cursor];g->jokers.slots[deluxe_cursor]=g->jokers.slots[deluxe_cursor+1];g->jokers.slots[++deluxe_cursor]=x;joker_clear_triggers(&g->jokers);
 }else if(deluxe_panel==3)audio_track_change(-1);
}
void deluxe_update(Game *g){
 int n=g->scoring.phase==SCORE_IDLE?1:deluxe_speed;
 while(n--){game_update(g);if(g->scoring.phase==SCORE_IDLE)break;}
}
int deluxe_remaining(const Game *g,int suit,int rank){
 if(suit<0||suit>3||rank<2||rank>14)return 0;
 if(g->screen!=SCREEN_BLIND)return 1;
 for(int i=g->deck.position;i<DECK_SIZE;i++)if(g->deck.cards[i].suit==suit&&g->deck.cards[i].rank==rank)return 1;
 return 0;
}
