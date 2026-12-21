#include "juice.h"
#include "texture.h"
#include "audio.h"
#include "deluxe.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#define PARTICLES 104
#define POPUPS 8
typedef struct {float x,y,vx,vy,size;int life,max;uint32_t color;UiSprite sprite;} Particle;
typedef struct {float x,y;int life,max;uint32_t color;char str[24];} Popup;
typedef struct {int id,life;float x,y,vx,vy;} Ghost;
static Particle parts[PARTICLES];static Popup pop[POPUPS];static Ghost ghosts[HAND_SIZE];
static Game previous;static int have_previous,frame,display_score,transition,shake;
static float cx[HAND_SIZE],cy[HAND_SIZE],delay[HAND_SIZE],pulse,bgx,bgy;
static uint32_t rng=0x38ca721bu;
static unsigned random_u(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static float rnd(void){return (random_u()&65535)/65535.0f;}
static float fclamp(float n,float lo,float hi){return n<lo?lo:n>hi?hi:n;}
static int card_id(const Card *c){return c->rank<2||c->rank>14||c->suit<0||c->suit>3?-1:c->suit*13+(c->rank==14?0:c->rank-1);}
static int color_pan(float x){return (int)fclamp(x*255/640,0,255);}
static void sparkle(float x,float y,int amount,uint32_t color,int celebration){
    for(int i=0;i<amount;i++){
        int k;for(k=0;k<PARTICLES&&parts[k].life>0;k++);if(k==PARTICLES)break;
        float vx=(rnd()-.5f)*(celebration?8:5),vy=celebration?1+rnd()*3:-1.6f-rnd()*3.8f;
        int life=(celebration?40:19)+(int)(rnd()*20);
        uint32_t rgb=color;
        if(celebration){static const uint32_t palette[]={0x00ffce65,0x005bf1b4,0x0080d6ff,0x00ec8fe7};rgb=palette[random_u()%4];}
        parts[k]=(Particle){x+(celebration?(rnd()-.5f)*500:0),y,vx,vy,4+rnd()*7,life,life,rgb,celebration?UI_FX_CONFETTI:UI_FX_STAR};
    }
}
static void ring(float x,float y,uint32_t color){
    for(int i=0;i<PARTICLES;i++)if(parts[i].life<=0){parts[i]=(Particle){x,y,0,0,25,18,18,color,UI_FX_RING};return;}
}
static void popup(float x,float y,const char *s,uint32_t color){
    int i;for(i=0;i<POPUPS&&pop[i].life>0;i++);if(i==POPUPS)i=0;
    pop[i]=(Popup){x,y,34,34,color,{0}};snprintf(pop[i].str,sizeof(pop[i].str),"%s",s);
}
static void deal(const Game *g){
    for(int i=0;i<HAND_SIZE;i++){cx[i]=214+i*51;cy[i]=394;delay[i]=(float)(i*2);}
    audio_play(SFX_DEAL,128);(void)g;
}
static void discard_ghosts(const Game *old){
    for(int i=0;i<HAND_SIZE;i++)if(old->hand[i].selected){
        ghosts[i]=(Ghost){card_id(&old->hand[i]),15,cx[i],cy[i],(rnd()-.5f)*5,-3-rnd()*3};
        sparkle(cx[i]+22,cy[i]+22,4,0x00ffdb9a,0);
    }
}
static void reset_fx(void){memset(parts,0,sizeof(parts));memset(pop,0,sizeof(pop));memset(ghosts,0,sizeof(ghosts));}
void juice_update(const Game *g){
    frame=(frame+1)%3600;
    bgx=fmodf(bgx+.23f,128);bgy=fmodf(bgy+.12f,96);
    pulse=.5f+.5f*sinf(frame*.065f);
    if(transition>0)transition--;
    if(shake>0)shake--;
    for(int i=0;i<PARTICLES;i++){Particle *p=&parts[i];if(p->life<=0)continue;p->life--;p->x+=p->vx;p->y+=p->vy;if(p->sprite==UI_FX_RING)p->size+=4.5f;else p->vy+=p->sprite==UI_FX_CONFETTI?.045f:.12f;}
    for(int i=0;i<POPUPS;i++)if(pop[i].life>0){pop[i].life--;pop[i].y-=.70f;}
    for(int i=0;i<HAND_SIZE;i++)if(ghosts[i].life>0){ghosts[i].life--;ghosts[i].x+=ghosts[i].vx;ghosts[i].y+=ghosts[i].vy;}
    if(!have_previous){previous=*g;have_previous=1;display_score=g->score;for(int i=0;i<HAND_SIZE;i++){cx[i]=214+i*51;cy[i]=350;}return;}
    const Game *o=&previous;
    if(g->screen!=o->screen){
        reset_fx();transition=14;
        if(g->screen==SCREEN_BLIND){deal(g);display_score=g->score;}
        else audio_play(g->screen==SCREEN_MENU?SFX_BACK:SFX_CONFIRM,128);
    }else if(g->screen==SCREEN_MENU&&g->menu_cursor!=o->menu_cursor)audio_play(SFX_MOVE,128);
    else if(g->screen==SCREEN_SHOP){
        if(g->cache_open&&!o->cache_open){audio_play(SFX_CONFIRM,128);sparkle(420,215,48,0x00ffce65,1);ring(420,215,0x00df8fff);shake=7;}
        else if(g->jokers.count>o->jokers.count){
            audio_play(SFX_BUY,128);float x=211+g->shop.cursor*139+66;sparkle(x,237,17,0x00ffce65,0);popup(x,245,"PURCHASED",0x00ffce65);
        }else if(g->money<o->money){audio_play(SFX_REROLL,128);transition=7;}
        else if(g->shop.cursor!=o->shop.cursor)audio_play(SFX_MOVE,128);
    }else if(g->screen==SCREEN_BLIND){
        if(g->round_state!=o->round_state&&g->round_state==ROUND_CLEARED){audio_play(SFX_WIN,128);sparkle(320,25,80,0,1);shake=12;}
        else if(g->round_state!=o->round_state&&g->round_state==ROUND_FAILED){audio_play(SFX_LOSE,128);shake=8;}
        if(g->discards_left<o->discards_left){audio_play(SFX_DISCARD,128);discard_ghosts(o);deal(g);}
        else if(g->scoring.phase==SCORE_IDLE&&o->scoring.phase!=SCORE_IDLE){deal(g);}
        else if(g->selected_count!=o->selected_count&&g->scoring.phase==SCORE_IDLE){
            audio_play(g->selected_count>o->selected_count?SFX_SELECT:SFX_UNSELECT,color_pan(214+g->cursor*51));
        }else if(g->cursor!=o->cursor&&g->scoring.phase==SCORE_IDLE)audio_play(SFX_MOVE,color_pan(214+g->cursor*51));
        const ScoringState *s=&g->scoring,*p=&o->scoring;
        if(s->phase==SCORE_HAND_BASE&&p->phase!=SCORE_HAND_BASE){audio_play(SFX_PLAY,128);shake=5;}
        if(s->phase==SCORE_CARD&&(p->phase!=SCORE_CARD||s->active_card!=p->active_card)&&s->active_card>=0&&s->active_card<HAND_SIZE){
            int i=s->active_card,step=s->scoring_card_cursor;
            if(step<0)step=0;
            if(step>4)step=4;
            float x=214+i*51+23,y=cy[i]-7;
            audio_play((SoundEffect)(SFX_CHIP0+step),color_pan(x));
            sparkle(x,y,12,0x0080d6ff,0);ring(x,y+21,0x0080d6ff);
            char text[24];snprintf(text,sizeof(text),"+%d",s->card_chip_value[i]);popup(x,y-12,text,0x0080d6ff);
        }
        if(s->phase==SCORE_JOKER&&(p->phase!=SCORE_JOKER||s->active_joker!=p->active_joker)&&s->active_joker>=0&&s->active_joker<MAX_JOKERS){
            float x=211+s->active_joker*82+37;
            audio_play(SFX_JOKER,color_pan(x));sparkle(x,70,19,0x00df8fff,0);ring(x,78,0x00df8fff);shake=7;
            popup(x,126,"JOKER!",0x00df8fff);
        }
        if(s->phase==SCORE_TOTAL&&p->phase!=SCORE_TOTAL){
            audio_play(SFX_TOTAL,128);sparkle(418,205,27,0x00ffce65,0);ring(418,213,0x00ffce65);shake=10;
            char text[24];snprintf(text,sizeof(text),"+%d",s->display_gain);popup(418,255,text,0x00ffce65);
        }
    }
    if(g->screen==SCREEN_BLIND){
        const Card *cards=g->scoring.phase==SCORE_IDLE?g->hand:g->scoring.played_hand;
        for(int i=0;i<HAND_SIZE;i++){
            float target=350-(cards[i].selected?14:0);
            if(delay[i]>0)delay[i]--;else cy[i]+=(target-cy[i])*.29f;
            cx[i]+=(214+i*51-cx[i])*.25f;
        }
        if(g->score<display_score)display_score=g->score;
        else if(g->score>display_score){int delta=g->score-display_score;display_score+=delta/6+1;if(display_score>g->score)display_score=g->score;}
    }
    previous=*g;
}
float juice_card_x(int slot){return cx[slot];}
float juice_card_y(int slot){return cy[slot];}
int juice_round_score(void){return display_score;}
float juice_pulse(void){return pulse;}
float juice_shake(void){return deluxe_shake&&shake>0?sinf(shake*2.7f)*shake*.45f:0;}
float juice_bg_x(void){return bgx;}
float juice_bg_y(void){return bgy;}
void juice_draw(void){
    for(int i=0;i<HAND_SIZE;i++){Ghost *g=&ghosts[i];if(g->life>0&&g->id>=0&&g->x>=0&&g->x+45<=640&&g->y>=0&&g->y+72<=480)
         texture_draw_card_tinted(g->id,g->x,g->y,45,72,17,((uint32_t)(g->life*220/15)<<24)|0xffffff);}
    for(int i=0;i<PARTICLES;i++){
        const Particle *p=&parts[i];if(p->life<=0)continue;
        float w=p->size,h=p->sprite==UI_FX_CONFETTI?w*.65f:w;
        float x=p->x-w/2,y=p->y-h/2;
        if(x<0||y<0||x+w>640||y+h>480)continue;
        unsigned a=(unsigned)(p->life*235/p->max);
        ui_sprite(p->sprite,x,y,w,h, p->sprite==UI_FX_CONFETTI?25:16,(a<<24)|(p->color&0xffffff));
    }
    for(int i=0;i<POPUPS;i++){
        Popup *p=&pop[i];if(p->life<=0)continue;
        float h=20,w=ui_text_width(p->str,h),x=fclamp(p->x-w/2,1,639-w);
        if(p->y<0||p->y+h>480)continue;
        unsigned alpha=(unsigned)(p->life*255/p->max);
        ui_text(x,p->y,p->str,h,18,(alpha<<24)|(p->color&0xffffff));
    }
    if(transition>0)ui_sprite(UI_FX_GLOW,0,0,640,480,28,((uint32_t)(transition*4)<<24)|0x00a5dfd0);
}
