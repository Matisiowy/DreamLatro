#include "renderer.h"
#include "texture.h"
#include "juice.h"
#include "audio.h"
#include "save.h"
#include "profile.h"
#include "deluxe.h"
#include "generated/menu_atlas_v2.h"
#include <dc/pvr.h>
#include <stdio.h>
#include <string.h>

#define WHITE 0xfff0f3eb
#define MUTED 0xffa4c6bf
#define GOLD  0xffffdc82
#define BLUE  0xff91d8ff
#define RED   0xffff938c
#define GREEN 0xff8ce6af

static void label(float x,float y,float max,float h,const char *s,uint32_t color,float z){
    float width=ui_text_width(s,h);
    if(width>max && width>0) h*=max/width;
    ui_text(x,y,s,h,z,color);
}
static void center(float x,float y,float max,float h,const char *s,uint32_t color,float z){
    float width=ui_text_width(s,h);if(width>max&&width>0)h*=max/width;
    ui_text(x-ui_text_width(s,h)/2,y,s,h,z,color);
}
static void number(float x,float y,float max,float h,int n,uint32_t color,float z){
    char s[32];snprintf(s,sizeof(s),"%d",n);label(x,y,max,h,s,color,z);
}
static void panel(UiSprite s,float x,float y,float w,float h){ui_panel(s,x,y,w,h,2);}
static void button(float x,float y,float w,float h,const char *s,int active) {
    panel(active?UI_PANEL_GOLD:UI_PANEL_TEAL,x,y,w,h);
    center(x+w/2,y+(h-18)/2,w-14,18,s,active?GOLD:WHITE,8);
}
static const char *blind_name(BlindType b) {
    switch(b){case BLIND_BIG:return "BIG BLIND";case BLIND_BOSS:return "BOSS BLIND";default:return "SMALL BLIND";}
}

static int card_id(const Card *c){
    if(c->rank<2||c->rank>14||c->suit<0||c->suit>3)return -1;
    return c->suit*13+(c->rank==14?0:c->rank-1);
}
static int joker_id(JokerType t){return t>JOKER_NONE&&t<JOKER_COUNT?t-1:-1;}
static float bounce(int frame,float height){
    if(frame<0||frame>=9)return 0;
    int d=frame-4;if(d<0)d=-d;return height*(1-(float)d/4);
}
static void background(const Game *g){
    static unsigned tick;tick=(tick+1)%12000;
    uint32_t color=g->screen==SCREEN_SHOP?0xffffc5ab:g->screen==SCREEN_BLIND&&g->blind_type==BLIND_BOSS?0xffff8cbb:0xffb7eaff;
    if(audio_theme()==1)color=0xffe6aaff;else if(audio_theme()==2)color=0xffffd09a;
    if(g->screen==SCREEN_BLIND&&g->scoring.phase==SCORE_TOTAL)color=0xffffe0b0;
    if(g->screen==SCREEN_BLIND&&g->round_state==ROUND_CLEARED)color=0xff9affc4;
    texture_backdrop(tick*.00157f,color);
}
static void menu(const Game *g){
    texture_draw_menu_sprite(MENU_SPRITE_LOGO,184,8,272,140,3);
    const char *names[]={"NEW RUN","CONTINUE","OPTIONS","COLLECTION","CREDITS"};
    for(int i=0;i<5;i++){
        float y=151+i*49;
        texture_draw_menu_sprite(g->menu_cursor==i?MENU_SPRITE_BUTTON_SELECTED:MENU_SPRITE_BUTTON_NORMAL,195,y,250,46,3);
        center(320,y+15,200,22,names[i],g->menu_cursor==i?GOLD:WHITE,8);
    }
    center(320,405,420,17,save_status(),save_available()?GREEN:MUTED,8);
    center(320,433,400,15,"A - SELECT",WHITE,8);
    center(320,459,300,13,"DREAMLATRO V1.1 DELUXE",MUTED,8);
}
static void setup_screen(const Game *g){
 char s[80];center(320,32,570,35,"CHOOSE YOUR ORIGIN",GOLD,8);
 panel(g->setup_cursor==0?UI_PANEL_GOLD:UI_PANEL_DARK,45,95,550,165);
 center(320,113,480,17,"ORIGIN / STARTING LOADOUT",MUTED,8);
 snprintf(s,sizeof s,"<  %s  >",origins[g->origin].name);center(320,150,500,35,s,WHITE,8);
 center(320,207,510,19,origins[g->origin].desc,GREEN,8);
 panel(g->setup_cursor==1?UI_PANEL_GOLD:UI_PANEL_DARK,45,275,550,94);
 snprintf(s,sizeof s,"DIFFICULTY  < %s >",difficulty_names[g->difficulty]);center(320,294,510,24,s,GOLD,8);
 snprintf(s,sizeof s,"TARGET SCALE %d%%",100+g->difficulty*25);center(320,335,500,16,s,MUTED,8);
 button(140,393,360,45,"A - CHOOSE SEED",1);
 center(320,453,550,14,"UP/DOWN ROW  LEFT/RIGHT CHANGE  B BACK",WHITE,8);
}
static void collection(const Game *g){
 const Profile *p=profile_get();char s[80];
 if(g->collection_page){
   center(320,23,560,31,"SIGNAL AWARDS",GOLD,8);
   const char *names[]={"FIRST CONTACT","COLLECTOR","DEEP SIGNAL","ORBIT BREAKER","HIGH VOLTAGE","SIGNAL MASTER"};
   const char *desc[]={"DISCOVER 1 JOKER","DISCOVER 25 JOKERS","REACH ANTE 5","COMPLETE A MISSION","SCORE 10000 IN ONE HAND","TRACE LEVEL 10"};
   int unlock[]={profile_count()>=1,profile_count()>=25,p->best_ante>=5,p->wins>=1,p->best_hand>=10000,p->trace_record>=10};
   for(int i=0;i<6;i++){float x=24+(i%2)*300,y=78+(i/2)*113;panel(unlock[i]?UI_PANEL_GOLD:UI_PANEL_DARK,x,y,292,104);center(x+146,y+13,270,21,names[i],unlock[i]?GOLD:MUTED,8);center(x+146,y+48,266,16,desc[i],WHITE,8);center(x+146,y+77,265,14,unlock[i]?"UNLOCKED":"LOCKED",unlock[i]?GREEN:MUTED,8);}
   center(320,452,570,15,"X COLLECTION / Y SIGNAL TRACE / B BACK",WHITE,8);return;
 }
 center(320,20,590,31,"JOKER COLLECTION",GOLD,8);
 snprintf(s,sizeof s,"%d / %d DISCOVERED",profile_count(),JOKER_COUNT-1);center(320,59,540,19,s,GREEN,8);
 int start=(g->collection_cursor/6)*6;
 for(int i=0;i<6&&start+i<JOKER_COUNT-1;i++){
   int idx=start+i;JokerType t=(JokerType)(idx+1);float x=24+i*100;
   panel(idx==g->collection_cursor?UI_PANEL_GOLD:UI_PANEL_DARK,x,92,92,155);
   if(profile_seen(t))texture_draw_joker(joker_id(t),x+17,102,58,87,5);
   else center(x+46,134,75,30,"?",MUTED,8);
   center(x+46,202,79,14,profile_seen(t)?joker_name(t):"UNKNOWN",WHITE,8);
   snprintf(s,sizeof s,"%02d",idx+1);center(x+46,225,75,12,s,MUTED,8);
 }
 JokerType t=(JokerType)(g->collection_cursor+1);
 panel(UI_PANEL_TEAL,24,261,592,72);center(320,272,560,22,profile_seen(t)?joker_name(t):"UNDISCOVERED",GOLD,8);
 center(320,305,560,17,profile_seen(t)?joker_short_effect(t):"BUY IN A RUN TO REVEAL",WHITE,8);
 panel(UI_PANEL_DARK,24,346,592,95);
 snprintf(s,sizeof s,"FINISHED %lu  WINS %lu  LOSSES %lu",(unsigned long)p->runs,(unsigned long)p->wins,(unsigned long)p->losses);center(320,358,565,18,s,WHITE,8);
 snprintf(s,sizeof s,"BEST ANTE %lu  BEST HAND %lu",(unsigned long)p->best_ante,(unsigned long)p->best_hand);center(320,391,565,18,s,GREEN,8);
 center(320,452,570,15,"DPAD BROWSE / X AWARDS / Y TRACE / B BACK",MUTED,8);
}
static void trace_screen(const Game *g){
 char s[80];center(320,25,590,34,"SIGNAL TRACE",GOLD,8);
 snprintf(s,sizeof s,"LEVEL %d / RECORD %lu",g->trace_len,(unsigned long)profile_get()->trace_record);center(320,70,560,20,s,GREEN,8);
 panel(UI_PANEL_DARK,120,110,400,267);
 int active=g->trace_phase==0?g->trace_seq[g->trace_pos]:-1;
 const int x[]={270,376,270,164},y[]={127,213,299,213};const char *name[]={"UP","RIGHT","DOWN","LEFT"};
 for(int i=0;i<4;i++){panel(i==active?UI_PANEL_GOLD:UI_PANEL_TEAL,x[i],y[i],100,65);center(x[i]+50,y[i]+21,85,24,name[i],i==active?GOLD:WHITE,8);}
 center(320,399,570,23,g->trace_phase<2?"WATCH THE SIGNAL":g->trace_phase==2?"REPEAT WITH D-PAD":"SIGNAL LOST / A RETRY",g->trace_phase==3?RED:GOLD,8);
 center(320,443,570,15,"VMU LCD SHOWS SIGNAL / B BACK",MUTED,8);
}
static void victory(const Game *g){
 char s[80];panel(UI_PANEL_GOLD,60,55,520,365);
 center(320,82,480,38,g->run_finished?"SIGNAL COMPLETE":"MISSION COMPLETE",GOLD,8);
 center(320,141,480,21,g->run_finished?"ENDLESS LIMIT REACHED":"ANTE 8 CLEARED",GREEN,8);
 snprintf(s,sizeof s,"ORIGIN %s / %s",origins[g->origin].name,difficulty_names[g->difficulty]);center(320,182,480,19,s,WHITE,8);
 snprintf(s,sizeof s,"BEST HAND %d   HANDS %d",g->best_hand,g->hand_count);center(320,219,480,21,s,WHITE,8);
 snprintf(s,sizeof s,"SEED %08lX",(unsigned long)g->seed);center(320,255,480,18,s,MUTED,8);
 if(!g->run_finished)button(125,302,390,45,"A - ENTER ENDLESS",1);
 button(125,360,390,40,"B - SAVE & MENU",0);center(320,433,560,16,save_status(),MUTED,8);
}
static void seed_screen(const Game *g){
    char seed[9],ch[2]={0};snprintf(seed,sizeof(seed),"%08lX",(unsigned long)g->seed);
    center(320,38,580,34,"CHOOSE RUN SEED",GOLD,8);
    panel(UI_PANEL_DARK,45,103,550,238);
    center(320,122,480,19,save_available()?"START REPLACES PREVIOUS RUN":"SAME SEED + SAME ACTIONS = SAME RUN",save_available()?GOLD:MUTED,8);
    for(int i=0;i<8;i++){float x=66+i*64;panel(i==g->seed_cursor?UI_PANEL_GOLD:UI_PANEL_TEAL,x,174,60,74);
      ch[0]=seed[i];center(x+30,192,50,35,ch,i==g->seed_cursor?GOLD:WHITE,8);}
    center(320,284,500,18,"LEFT/RIGHT - DIGIT    UP/DOWN - VALUE",WHITE,8);
    button(60,369,250,46,"X - RANDOMIZE",0);
    button(330,369,250,46,"A - START RUN",1);
    center(320,442,400,18,"B - BACK",MUTED,8);
}
static void pause_screen(const Game *g){
    char s[80];ui_panel(UI_PANEL_DARK,32,44,576,392,30);
    const char *tabs[]={"PAUSE","DECK","JOKERS","JUKEBOX","SETTINGS"};
    center(320,64,535,25,tabs[deluxe_panel],GOLD,40);
    for(int i=0;i<5;i++){ui_panel(i==deluxe_panel?UI_PANEL_GOLD:UI_PANEL_TEAL,48+i*110,101,104,30,31);center(100+i*110,109,96,13,tabs[i],i==deluxe_panel?GOLD:WHITE,40);}
    if(deluxe_panel==0){
      snprintf(s,sizeof s,"SEED %08lX",(unsigned long)g->seed);center(320,154,520,22,s,WHITE,40);
      center(320,201,520,21,save_status(),strstr(save_status(),"FAILED")||strstr(save_status(),"MISSING")?RED:GREEN,40);
      center(320,253,520,20,"A / START - RESUME",WHITE,40);
      center(320,295,520,20,"X - SAVE TO VMU",WHITE,40);
      center(320,337,520,20,"Y - SAVE & MENU",GOLD,40);
    }else if(deluxe_panel==1){
      const char *ranks[]={"2","3","4","5","6","7","8","9","T","J","Q","K","A"};
      const char *suits[]={"SPADE","HEART","CLUB","DIAMOND"};
      int n=0;
      for(int r=0;r<13;r++)center(130+r*35,151,31,16,ranks[r],MUTED,40);
      for(int suit=0;suit<4;suit++){
       center(83,192+suit*40,72,13,suits[suit],WHITE,40);
       for(int r=0;r<13;r++){int remaining=deluxe_remaining(g,suit,r+2);n+=remaining;ui_panel(remaining?UI_PANEL_TEAL:UI_PANEL_DARK,116+r*35,182+suit*40,28,30,32);center(130+r*35,190+suit*40,24,16,remaining?"1":"-",remaining?GREEN:MUTED,40);}
      }
      snprintf(s,sizeof s,"%d CARDS IN %s",n,g->screen==SCREEN_BLIND?"DRAW PILE":"STARTING DECK");center(320,356,520,20,s,GOLD,40);
    }else if(deluxe_panel==2){
      if(!g->jokers.count)center(320,220,520,22,"NO JOKERS OWNED",MUTED,40);
      for(int i=0;i<MAX_JOKERS;i++){
       float x=48+i*110;ui_panel(i==deluxe_cursor?UI_PANEL_GOLD:UI_PANEL_TEAL,x,150,104,142,32);
       if(i<g->jokers.count){texture_draw_joker(joker_id(g->jokers.slots[i].type),x+25,159,54,81,35);center(x+52,251,94,15,joker_name(g->jokers.slots[i].type),WHITE,40);}
       else center(x+52,210,90,16,"EMPTY",MUTED,40);
      }
      if(g->jokers.count){center(320,309,530,18,joker_short_effect(g->jokers.slots[deluxe_cursor].type),GOLD,40);center(320,350,530,16,"UP/DOWN SELECT  A LEFT  X RIGHT  Y SAVE",WHITE,40);}
    }else if(deluxe_panel==3){
      int state=audio_disc_state();center(320,158,530,18,state==2?"CDI STREAMING":state==1?"BUFFERING DISC":"ELF DEBUG LOOP",state==2?GREEN:GOLD,40);
      center(320,205,520,30,audio_track_name(),WHITE,40);
      if(state){snprintf(s,sizeof s,"TRACK %02d / 23",audio_track_index()+1);center(320,254,520,20,s,GOLD,40);}
      snprintf(s,sizeof s,"BUFFER UNDERRUNS %u",audio_underruns());center(320,293,520,16,s,MUTED,40);
      center(320,350,520,17,"A NEXT / X PREVIOUS / UP DOWN",WHITE,40);
    }else{
      snprintf(s,sizeof s,"SCORING SPEED  X%d",deluxe_speed);center(320,192,520,24,s,deluxe_cursor==0?GOLD:WHITE,40);
      snprintf(s,sizeof s,"SCREEN SHAKE  %s",deluxe_shake?"ON":"OFF");center(320,264,520,24,s,deluxe_cursor==1?GOLD:WHITE,40);
      center(320,350,520,17,"UP/DOWN SELECT / A CHANGE",MUTED,40);
    }
    center(320,407,550,14,"LEFT/RIGHT TAB  B/START RESUME",MUTED,40);

}
static void options(void){
    char value[32];center(320,25,400,34,"OPTIONS",GOLD,8);
    panel(UI_PANEL_DARK,24,85,290,300);
    center(169,97,250,22,"CONTROLS",GOLD,8);
    texture_draw_menu_sprite(MENU_SPRITE_DREAMCAST_PAD,90,132,158,128,3);
    const int icons[]={MENU_SPRITE_BTN_A,MENU_SPRITE_BTN_X,MENU_SPRITE_BTN_Y};
    const char *labels[]={"SELECT / BUY","DISCARD / REROLL","PLAY / NEXT"};
    for(int i=0;i<3;i++){float y=265+36*i;texture_draw_menu_sprite(icons[i],45,y,23,24,3);label(77,y+4,218,17,labels[i],WHITE,8);}
    panel(UI_PANEL_DARK,328,85,288,300);center(472,97,250,22,"AUDIO",GOLD,8);
    int level[]={audio_music_level(),audio_sfx_level()};
    const char *names[]={"MUSIC VOLUME","SFX VOLUME"};
    for(int i=0;i<2;i++){
        float y=130+i*76;
        panel(audio_option_cursor()==i?UI_PANEL_GOLD:UI_PANEL_TEAL,342,y,260,69);
        label(355,y+10,230,18,names[i],WHITE,8);
        snprintf(value,sizeof(value),"%d%%",level[i]);center(472,y+32,230,22,value,GOLD,8);
        ui_sprite(UI_PANEL_BLUE,355,y+55,234,7,5,0xff607e91);
        if(level[i]>0)ui_sprite(UI_PANEL_GOLD,355,y+55,234*level[i]/100.0f,7,6,0xffffffff);
    }
    panel(audio_option_cursor()==2?UI_PANEL_GOLD:UI_PANEL_TEAL,342,282,260,66);label(355,292,230,17,"BACKDROP THEME",WHITE,8);const char *themes[]={"AURORA","VIOLET","AMBER"};center(472,316,230,21,themes[audio_theme()],GOLD,8);
    center(472,361,248,14,"UP/DOWN    LEFT/RIGHT",MUTED,8);
    button(190,421,260,40,"B - RETURN TO MENU",0);
}
static void credits(void){
    center(320,33,500,35,"DREAMLATRO",GOLD,8);
    center(320,83,550,18,"A POKER ROGUELITE FOR DREAMCAST",MUTED,8);
    panel(UI_PANEL_TEAL,151,131,338,95);center(320,145,290,19,"PROGRAMMING",GOLD,8);
    center(320,178,290,23,"MATEUSZ OBIREK",WHITE,8);
    panel(UI_PANEL_DARK,151,246,338,95);center(320,260,290,19,"GRAPHICS",GOLD,8);
    center(320,293,290,20,"ORIGINAL SIGNAL DECK",WHITE,8);
    texture_draw_menu_sprite(MENU_SPRITE_CARD_FAN,29,179,107,84,3);
    texture_draw_menu_sprite(MENU_SPRITE_CHIP_RED,514,197,72,64,3);
    center(320,367,400,16,"DELUXE V1.1 / MUSIC BY RUSTED MUSIC STUDIO",MUTED,8);
    button(190,421,260,40,"B - RETURN TO MENU",0);
}
static void blind_select(const Game *g){
    char s[64];center(320,23,550,30,"NEXT BLIND",GOLD,8);
    snprintf(s,sizeof(s),"ANTE %d   /   $%d",g->ante,g->money);center(320,64,550,21,s,WHITE,8);
    for(int i=0;i<3;i++){
        float x=26+i*200;
        int active=(int)g->blind_type==i;
        panel(active?UI_PANEL_GOLD:UI_PANEL_DARK,x,117,188,270);
        center(x+94,137,168,22,blind_name((BlindType)i),active?GOLD:MUTED,8);
        ui_sprite((UiSprite)(UI_CHIP_SMALL+i),x+44,172,100,79,4,0xffffffff);
        center(x+94,264,165,15,"TARGET SCORE",MUTED,8);
        snprintf(s,sizeof(s),"%d",run_target(g->ante,i,g->difficulty,g->boss));center(x+94,286,166,32,s,WHITE,8);
        snprintf(s,sizeof(s),"REWARD $%d",3+i);center(x+94,329,165,19,s,GREEN,8);
        center(x+94,360,165,17,active?"READY":i<(int)g->blind_type?"CLEARED":"UPCOMING",active?GOLD:MUTED,8);
    }
    snprintf(s,sizeof s,"%s: %s",boss_names[g->boss],boss_desc[g->boss]);center(320,398,600,15,s,GOLD,8);
    button(190,421,260,40,"A - START BLIND",1);
}
static void jokers(const Game *g,float x,float y,int shop){
    label(x,y,420,19,shop?"OWNED JOKERS":"JOKERS",MUTED,8);
    for(int i=0;i<MAX_JOKERS;i++){
        float xx=x+i*82, yy=y+27;
        int id=joker_id(g->jokers.slots[i].type);
        if(g->scoring.phase==SCORE_JOKER&&g->scoring.active_joker==i){
            yy-=bounce(g->scoring.phase_frame,8);
            float r=92+juice_pulse()*14;
            ui_sprite(UI_FX_GLOW,xx+37-r/2,yy+40-r/2,r,r,3,0xb0de83ff);
        }
        panel(g->jokers.triggered[i]&&id>=0?UI_PANEL_PURPLE:UI_PANEL_DARK,xx,yy,74,81);
        if(id>=0){
            float angle=g->scoring.phase==SCORE_JOKER&&g->scoring.active_joker==i?(juice_pulse()-.5f)*.16f:0;
            texture_draw_joker_rotated(id,xx+14,yy+6,46,69,4,angle);
        }
        else center(xx+37,yy+32,66,15,"EMPTY",MUTED,8);
    }
}
static void hud(const Game *g){
    char s[80];
    panel(UI_PANEL_DARK,12,12,184,456);
    center(104,24,164,22,g->blind_type==BLIND_BOSS?boss_names[g->boss]:blind_name(g->blind_type),GOLD,8);
    snprintf(s,sizeof(s),"ANTE %d / ROUND %d",g->ante,g->blind_number);center(104,54,164,14,s,MUTED,8);
    panel(UI_PANEL_TEAL,22,78,164,106);
    label(32,87,144,15,"ROUND SCORE",MUTED,8);
    number(32,110,144,30,juice_round_score(),WHITE,8);
    snprintf(s,sizeof(s),"TARGET %d",g->blind_target);label(32,147,144,17,s,GOLD,8);
    float p=g->blind_target>0?(float)juice_round_score()/g->blind_target:0;if(p>1)p=1;if(p<0)p=0;
    ui_sprite(UI_PANEL_BLUE,32,169,144,7,5,0xff607e91);
    if(p>0)ui_sprite(UI_PANEL_GOLD,32,169,144*p,7,6,0xffffffff);
    panel(UI_PANEL_DARK,22,194,164,143);
    int scoring=g->scoring.phase!=SCORE_IDLE;
    PokerHand hand=scoring?g->scoring.final_result.hand:g->last_result.hand;
    center(104,202,148,19,hand==HAND_NONE?"HAND RESULT":poker_hand_name(hand),GOLD,8);
    center(61,231,69,15,"CHIPS",BLUE,8);center(147,231,69,15,"MULT",RED,8);
    int chips=scoring?g->scoring.display_chips:g->last_result.chips;
    int mult=scoring?g->scoring.display_mult:g->last_result.mult;
    int gain=scoring?g->scoring.display_gain:g->last_result.gain;
    snprintf(s,sizeof(s),"%d",chips);center(61,252,68,24,s,BLUE,8);
    center(104,252,15,20,"X",MUTED,8);
    snprintf(s,sizeof(s),"%d",mult);center(147,252,68,24,s,RED,8);
    center(104,285,148,14,"HAND TOTAL",MUTED,8);
    snprintf(s,sizeof(s),"%d",gain);center(104,304,145,24,s,GOLD,8);
    panel(UI_PANEL_BLUE,22,346,79,64);panel(UI_PANEL_RED,107,346,79,64);
    center(61,351,71,14,"HANDS",BLUE,8);center(147,351,71,14,"DISCARDS",RED,8);
    snprintf(s,sizeof(s),"%d",g->hands_left);center(61,372,70,26,s,WHITE,8);
    snprintf(s,sizeof(s),"%d",g->discards_left);center(147,372,70,26,s,WHITE,8);
    snprintf(s,sizeof(s),"MONEY  $%d",g->money);center(104,426,161,22,s,GREEN,8);
}
static void gameplay(const Game *g){
    hud(g);jokers(g,211,12,0);
    panel(UI_PANEL_DARK,208,135,420,174);
    const ScoringState *s=&g->scoring;
    char line[80];
    if(s->phase==SCORE_CARD&&s->active_card>=0&&s->active_card<HAND_SIZE){
        snprintf(line,sizeof(line),"CARD +%d CHIPS",s->card_chip_value[s->active_card]);
        center(418+juice_shake(),196,392,30,line,BLUE,8);
    }else if(s->phase==SCORE_JOKER&&s->active_joker>=0&&s->active_joker<MAX_JOKERS){
        int i=s->active_joker;center(418+juice_shake(),173,392,27,joker_name(g->jokers.slots[i].type),GOLD,8);
        snprintf(line,sizeof(line),"+%d CHIPS   +%d MULT",g->jokers.chips_added[i],g->jokers.mult_added[i]);
        center(418,219,392,22,line,WHITE,8);
    }else if(s->phase==SCORE_TOTAL||s->phase==SCORE_FINISHED){
        center(418,166,390,21,"HAND TOTAL",GOLD,8);
        snprintf(line,sizeof(line),"%d",s->display_gain);
        center(418+juice_shake(),194,380,42+juice_pulse()*4,line,GOLD,8);
    }else if(s->phase!=SCORE_IDLE){
        center(418,197,392,25,poker_hand_name(s->final_result.hand),GOLD,8);
    }else{
        PokerResult p=game_preview(g);
        if(g->selected_count&&p.hand!=HAND_NONE){snprintf(line,sizeof line,"%s / LV %d",poker_hand_name(p.hand),g->hand_level[p.hand]);center(418,159,392,24,line,GOLD,8);
          snprintf(line,sizeof line,"%d X %d = %d",p.chips,p.mult,p.gain);center(418,200,392,30,line,GREEN,8);}
        else center(418,183,392,24,"YOUR HAND",MUTED,8);
        snprintf(line,sizeof(line),"%d / %d SELECTED   B SORT",g->selected_count,MAX_SELECTED);center(418,252,392,17,line,WHITE,8);
        if(g->blind_type==BLIND_BOSS)center(418,280,392,15,boss_desc[g->boss],RED,8);
    }
    for(int i=0;i<HAND_SIZE;i++){
        const Card *c=s->phase==SCORE_IDLE?&g->hand[i]:&s->played_hand[i];
        float x=juice_card_x(i),y=juice_card_y(i);
        int active=s->phase==SCORE_CARD&&s->active_card==i;
        if(active)y-=bounce(s->phase_frame,19);
        if(active)ui_sprite(UI_FX_GLOW,x-12,y-10,69,92,3,0xc080d6ff);
        if(c->selected||active||i==g->cursor)ui_panel(active?UI_PANEL_BLUE:UI_PANEL_GOLD,x-3,y-3,51,78,3);
        float angle=active?(juice_pulse()-.5f)*.18f:c->selected?(i%2?.035f:-.035f):0;
        texture_draw_card_rotated(card_id(c),x,y,45,72,5,angle,c->rank>=2&&c->rank<=14&&g->rank_bonus[c->rank]?0xffb5f4ff:0xffffffff);
        if(c->rank>=2&&c->rank<=14&&g->rank_bonus[c->rank]){snprintf(line,sizeof line,"+%d",g->rank_bonus[c->rank]);center(x+22,y+55,40,13,line,BLUE,9);}
    }
    if(g->round_state==ROUND_PLAYING){
        button(208,437,132,31,"A SELECT",0);button(349,437,132,31,"X DISCARD",0);button(490,437,138,31,"Y PLAY",1);
    }else{
        int cleared=g->round_state==ROUND_CLEARED;
        ui_panel(cleared?UI_PANEL_TEAL:UI_PANEL_RED,222,166,392,112,20);
        center(418,181,365,31,cleared?"BLIND CLEARED":"BLIND FAILED",cleared?GREEN:RED,21);
        center(418,230,365,23,cleared?"Y - SHOP":"Y - NEW RUN",WHITE,21);
    }
}
static void shop(const Game *g){
    char s[80];panel(UI_PANEL_DARK,12,12,184,456);
    center(104,28,162,28,"OUTPOST",GOLD,8);
    panel(UI_PANEL_TEAL,22,84,164,80);
    label(33,94,140,16,"MONEY",MUTED,8);snprintf(s,sizeof(s),"$%d",g->money);label(33,121,140,29,s,GREEN,8);
    snprintf(s,sizeof(s),"LAST REWARD $%d",g->last_reward);center(104,183,164,16,s,WHITE,8);
    snprintf(s,sizeof(s),g->cache_open?"CACHE OPEN":"X REROLL $%d",g->shop.reroll_cost);button(22,225,164,48,s,0);
    button(22,293,164,48,g->cache_open?"CLAIM CACHE":"Y NEXT BLIND",!g->cache_open);
    center(104,367,166,16,"UP/DOWN TAB",MUTED,8);center(104,397,166,16,"A BUY / SELL",WHITE,8);
    jokers(g,211,12,1);
    const char *tabs[]={"JOKERS","WORKSHOP","INVENTORY","CACHE"};
    for(int i=0;i<4;i++)button(211+i*104,131,98,31,tabs[i],g->shop_tab==i);
    if(g->shop_tab==0){
      for(int i=0;i<SHOP_SIZE;i++){
        const ShopOffer *o=&g->shop.offers[i];float x=211+i*139;
        panel(i==g->shop.cursor?UI_PANEL_GOLD:UI_PANEL_DARK,x,173,132,174);
        if(o->sold){center(x+66,225,111,24,"SOLD",MUTED,8);continue;}
        texture_draw_joker(joker_id(o->joker),x+39,181,54,81,5);
        center(x+66,269,118,17,joker_name(o->joker),WHITE,8);
        const char *rarity[]={"COMMON","RARE","RELIC"};center(x+66,293,118,14,rarity[joker_rarity(o->joker)],MUTED,8);
        snprintf(s,sizeof(s),"$%d",o->price);center(x+66,317,110,21,s,GOLD,8);
      }
      const ShopOffer *o=&g->shop.offers[g->shop.cursor];
      panel(UI_PANEL_TEAL,211,360,410,67);label(223,367,386,20,o->sold?"SOLD":joker_name(o->joker),GOLD,8);
      if(!o->sold)label(223,397,386,18,joker_short_effect(o->joker),WHITE,8);
    }else if(g->shop_tab==1){
      const char *titles[]={"HAND LAB","CARD FORGE","SUPPLY"};
      for(int i=0;i<3;i++){float x=211+i*139;panel(i==g->shop.cursor?UI_PANEL_GOLD:UI_PANEL_DARK,x,173,132,174);
        center(x+66,185,118,19,titles[i],GOLD,8);
        ui_sprite(i==0?UI_CHIP_BIG:i==1?UI_CHIP_SMALL:UI_CHIP_BOSS,x+36,212,60,48,4,0xffffffff);
        if(i==0)snprintf(s,sizeof s,"%s LV%d",poker_hand_name(g->upgrade_hand),g->hand_level[g->upgrade_hand]);
        if(i==1)snprintf(s,sizeof s,"RANK %d +5",g->upgrade_rank);
        if(i==2)snprintf(s,sizeof s,"%s",g->upgrade_perk==0?"+1 HAND":g->upgrade_perk==1?"+1 DISCARD":"+1 INTEREST");
        center(x+66,268,118,16,s,WHITE,8);
        if(!game_upgrade_available(g,i))snprintf(s,sizeof s,"SOLD / MAX");else snprintf(s,sizeof s,"$%d",game_upgrade_price(g,i));
        center(x+66,317,118,21,s,GREEN,8);
      }
      panel(UI_PANEL_TEAL,211,360,410,67);
      center(416,374,385,19,g->shop.cursor==0?"HAND LEVEL: +12 CHIPS +1 MULT":g->shop.cursor==1?"PERMANENT +5 CHIPS FOR THAT RANK":"PERMANENT RUN SUPPLY",GOLD,8);
      center(416,401,385,15,"APPLIES TO ALL FUTURE BLINDS",WHITE,8);
    }else if(g->shop_tab==2){
      panel(UI_PANEL_DARK,211,173,410,174);
      if(g->jokers.count==0)center(416,242,380,23,"NO JOKERS OWNED",MUTED,8);
      else {
        for(int i=0;i<g->jokers.count;i++){float x=219+i*80;panel(i==g->owned_cursor?UI_PANEL_GOLD:UI_PANEL_TEAL,x,186,74,132);texture_draw_joker(joker_id(g->jokers.slots[i].type),x+13,197,48,72,5);center(x+37,282,66,13,joker_name(g->jokers.slots[i].type),WHITE,8);}
      }
      panel(UI_PANEL_TEAL,211,360,410,67);
      if(g->jokers.count){JokerType t=g->jokers.slots[g->owned_cursor].type;snprintf(s,sizeof s,"SELL %s FOR $%d",joker_name(t),game_sell_price(g));center(416,371,386,19,s,GOLD,8);center(416,398,386,16,joker_short_effect(t),WHITE,8);}
    }else{
      panel(UI_PANEL_DARK,211,173,410,174);
      if(!g->cache_open){center(416,200,380,28,g->cache_bought?"CACHE DEPLETED":"SIGNAL CACHE",GOLD,8);center(416,248,380,19,g->cache_bought?"ONE CACHE PER OUTPOST":"$6 / REVEAL 3 / KEEP 1",WHITE,8);center(416,293,380,17,"HAND LAB / FORGE / JOKER",MUTED,8);}
      else{
       for(int i=0;i<3;i++){float x=218+i*134;panel(i==g->cache_cursor?UI_PANEL_GOLD:UI_PANEL_TEAL,x,182,126,150);
        if(i==2){texture_draw_joker(joker_id(g->cache_joker),x+38,188,50,75,5);center(x+63,276,112,16,joker_name(g->cache_joker),WHITE,8);center(x+63,303,112,13,"OR $3 IF FULL",MUTED,8);}
        else{ui_sprite(i==0?UI_CHIP_BIG:UI_CHIP_SMALL,x+36,207,54,43,4,0xffffffff);if(i==0)snprintf(s,sizeof s,"%s +1 LV",poker_hand_name(g->cache_hand));else snprintf(s,sizeof s,"RANK %d +5",g->cache_rank);center(x+63,276,112,15,s,WHITE,8);}
       }
      }
      panel(UI_PANEL_TEAL,211,360,410,67);center(416,374,385,20,g->cache_open?"CHOOSE ONE REWARD":"OPTIONAL BONUS CACHE",GOLD,8);center(416,401,385,15,g->cache_open?"LEFT/RIGHT SELECT / A CLAIM":"A - OPEN CACHE",WHITE,8);
    }
    const char *feedback=g->feedback==1?"NOT AVAILABLE / NOT ENOUGH MONEY":g->feedback==2?"PURCHASE COMPLETE":g->feedback==3?"JOKER SOLD":g->cache_open?"A CLAIM / LEFT RIGHT SELECT":"A BUY / SELL   X REROLL   Y NEXT";
    button(211,437,410,31,feedback,0);
}
void renderer_init(void){
    pvr_init_defaults();
    if(!texture_init())puts("DreamLatro: initial texture load failed");
}
void renderer_draw(const Game *g){
    juice_update(g);
    /* All VRAM transitions occur before a scene; game logic may request game mode too. */
    int menu_mode=g->screen==SCREEN_MENU||g->screen==SCREEN_OPTIONS||g->screen==SCREEN_CREDITS||g->screen==SCREEN_SEED||g->screen==SCREEN_SETUP;
    int ready=menu_mode?texture_load_menu():texture_load_game();
    pvr_wait_ready();
    sprite_begin();background(g);
    if(!ready)center(320,208,580,22,"TEXTURE LOAD FAILED - CHECK SERIAL LOG",RED,8);
    else switch(g->screen){
        case SCREEN_MENU:menu(g);break;
        case SCREEN_SEED:seed_screen(g);break;
        case SCREEN_SETUP:setup_screen(g);break;
        case SCREEN_COLLECTION:collection(g);break;
        case SCREEN_VICTORY:victory(g);break;
        case SCREEN_TRACE:trace_screen(g);break;
        case SCREEN_OPTIONS:options();break;
        case SCREEN_CREDITS:credits();break;
        case SCREEN_BLIND_SELECT:blind_select(g);break;
        case SCREEN_SHOP:shop(g);break;
        case SCREEN_BLIND:gameplay(g);break;
    }
    if(ready){juice_draw();if(session_paused)pause_screen(g);}
    pvr_scene_begin();
    pvr_list_begin(PVR_LIST_OP_POLY);pvr_list_finish();
    pvr_list_begin(PVR_LIST_TR_POLY);sprite_flush();pvr_list_finish();
    pvr_scene_finish();
}
