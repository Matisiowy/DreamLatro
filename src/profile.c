#include "profile.h"
#include "save.h"
#include "audio.h"
#include <string.h>
#define PROFILE_MAGIC 0x31504644u
static Profile p;
static int slot=-1,dirty;
static uint32_t checksum(const Profile *in){
 const unsigned char *b=(const unsigned char*)in;uint32_t c=~0u;
 for(size_t n=0;n<offsetof(Profile,crc);n++){c^=b[n];for(int j=0;j<8;j++)c=(c>>1)^(0xedb88320u&(0u-(c&1u)));}
 return ~c;
}
static int valid(const Profile *in){return in->magic==PROFILE_MAGIC&&in->version==1&&in->crc==checksum(in)&&in->music>=0&&in->music<=100&&in->sfx>=0&&in->sfx<=100&&in->theme>=0&&in->theme<3;}
const Profile *profile_get(void){return &p;}
int profile_seen(JokerType t){return t>0&&t<JOKER_COUNT&&((p.seen[t/32]>>(t%32))&1u);}
int profile_count(void){int n=0;for(int i=1;i<JOKER_COUNT;i++)n+=profile_seen(i);return n;}
void profile_init(void){
 memset(&p,0,sizeof p);p.magic=PROFILE_MAGIC;p.version=1;p.music=40;p.sfx=75;slot=-1;dirty=0;
 for(int i=0;i<2;i++){Profile q;if(storage_read_blob(i+2,&q,sizeof q)&&valid(&q)&&(slot<0||(int32_t)(q.generation-p.generation)>0)){p=q;slot=i;}}
 audio_set_levels(p.music,p.sfx);audio_set_theme(p.theme);
}
int profile_flush(void){
 if(!dirty)return 1;
 if(!save_storage_present())return 0;
 Profile q=p,r;q.generation++;q.crc=checksum(&q);int next=slot==0?1:0;
 if(!storage_write_blob(next+2,&q,sizeof q)||!storage_read_blob(next+2,&r,sizeof r)||memcmp(&q,&r,sizeof q)||!valid(&r))return 0;
 p=q;slot=next;dirty=0;return 1;
}
void profile_settings(void){if(p.music!=audio_music_level()||p.sfx!=audio_sfx_level()||p.theme!=audio_theme()){p.music=audio_music_level();p.sfx=audio_sfx_level();p.theme=audio_theme();dirty=1;profile_flush();}}
void profile_tick(const Game *g){
 if(g->screen==SCREEN_TRACE){if(g->trace_best>(int)p.trace_record){p.trace_record=g->trace_best;dirty=1;profile_flush();}return;}
 if(g->screen!=SCREEN_BLIND&&g->screen!=SCREEN_SHOP&&g->screen!=SCREEN_VICTORY&&g->screen!=SCREEN_BLIND_SELECT)return;
 int changed=0;
 for(int i=0;i<g->jokers.count;i++){JokerType t=g->jokers.slots[i].type;if(t>0&&t<JOKER_COUNT&&!profile_seen(t)){p.seen[t/32]|=1u<<(t%32);changed=1;}}
 if(g->run_won&&p.last_win!=g->run_id){p.last_win=g->run_id;p.wins++;changed=1;}
 if(g->run_finished&&p.last_finished!=g->run_id){p.last_finished=g->run_id;p.runs++;if(!g->run_won)p.losses++;p.total_hands+=g->hand_count;changed=1;}
 if(g->ante>(int)p.best_ante){p.best_ante=g->ante;changed=1;}
 if(g->best_hand>(int)p.best_hand){p.best_hand=g->best_hand;changed=1;}
 if(changed){dirty=1;profile_flush();}
}
