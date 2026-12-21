#include "content.h"
#include <stdint.h>
const Origin origins[ORIGIN_COUNT]={
 {"VOYAGER","BALANCED / $4 START",4,3,4,0,0,0},
 {"DRIFTER","5 HANDS / 2 DISCARDS",5,2,3,0,0,0},
 {"SALVAGER","3 HANDS / 5 DISCARDS",3,5,4,0,0,0},
 {"MINT","$10 START / EXTRA INTEREST",4,3,10,0,0,1},
 {"FOUNDRY","+12 BASE CHIPS / 2 DISCARDS",4,2,3,12,0,0},
 {"NEON","+1 BASE MULT / 3 HANDS",3,3,5,0,1,0},
 {"ORBITAL","5 HANDS / $0 START / 2 DISCARDS",5,2,0,4,0,0},
 {"ECHO","4 DISCARDS / +6 BASE CHIPS",4,4,2,6,0,0}
};
const char *difficulty_names[]={"CRUISE","SIGNAL","STORM","VOID"};
const char *boss_names[]={"STATIC","BLACKOUT","TIDAL LOCK","RED SHIFT","COLD FRONT","GRAVITY","ECLIPSE","FINAL SIGNAL"};
const char *boss_desc[]={"ONE FEWER DISCARD","FACE CARDS LOSE CHIPS","REPEAT HAND: HALF MULT","HEARTS LOSE CARD CHIPS","ONE FEWER HAND","EXTRA TARGET SCORE","UPGRADES DORMANT","FINAL ANTE: +25% TARGET"};
int score_product(int a,int b){int64_t n=(int64_t)a*b;return n>SCORE_CAP?SCORE_CAP:n<0?0:(int)n;}
int score_add(int a,int b){int64_t n=(int64_t)a+b;return n>SCORE_CAP?SCORE_CAP:n<0?0:(int)n;}
int boss_for(unsigned seed,int ante){if(ante==MISSION_ANTE)return 7;return (int)((seed%7u+(unsigned)(ante-1))%7u);}
int run_target(int ante,int blind,int difficulty,int boss){
 int64_t n=220;
 for(int i=1;i<ante&&n<SCORE_CAP;i++)n=n*135/100+55;
 n=n*(blind==0?100:blind==1?140:185)/100;
 n=n*(100+difficulty*25)/100;
 if(blind==2&&(boss==5||boss==7))n=n*125/100;
 return n>SCORE_CAP?SCORE_CAP:(int)n;
}
