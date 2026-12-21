#include "vmu.h"
#include "lcd.h"
#include "save.h"
#include <kos.h>
#include <dc/maple.h>
#include <dc/maple/vmu.h>
#include <dc/vmu_fb.h>
#include <string.h>
static vmufb_t fb;
static uint8_t previous[192];
static maple_device_t *last_dev;
static unsigned frame;
static int force=1;
static RoundState last_round=ROUND_PLAYING;
static GameScreen last_screen=SCREEN_MENU;
static int last_hands=-1;
static maple_device_t *find_vmu_clock(void) {
    return maple_enum_type(
        0,
        MAPLE_FUNC_CLOCK
    );
}

static void beep_raw(
    uint32_t effect
) {
    maple_device_t *dev =
        find_vmu_clock();

    if(!dev)
        return;

    vmu_beep_raw(
        dev,
        effect
    );
}

void dreamlatro_vmu_event(
    DreamLatroVmuEvent event
) {
    switch(event) {
        case VMU_EVENT_SELECT:
            beep_raw(0x00002040);
            break;

        case VMU_EVENT_BUY:
            beep_raw(0x00004080);
            break;

        case VMU_EVENT_REROLL:
            beep_raw(0x00003060);
            break;

        case VMU_EVENT_BLIND_START:
            beep_raw(0x000050a0);
            break;

        case VMU_EVENT_BOSS_START:
            beep_raw(0x000065f0);
            break;

        case VMU_EVENT_BLIND_CLEAR:
            beep_raw(0x00004590);
            break;

        case VMU_EVENT_LAST_HAND:
            beep_raw(0x000070e0);
            break;

        case VMU_EVENT_RUN_OVER:
            beep_raw(0x000060c0);
            break;

        default:
            break;
    }
}


void dreamlatro_vmu_init(void){force=1;last_dev=NULL;}
void dreamlatro_vmu_update(const Game *g){
 if(++frame%5)return;
 maple_device_t *dev=maple_enum_type(0,MAPLE_FUNC_LCD);
 if(!dev){last_dev=NULL;force=1;return;}
 if(dev!=last_dev){last_dev=dev;force=1;}
 uint8_t bits[192];lcd_render(g,session_paused,save_status(),bits);
 if(force||memcmp(bits,previous,192)){
   vmufb_clear(&fb);vmufb_paint_area(&fb,0,0,48,32,bits);vmufb_present(&fb,dev);
   memcpy(previous,bits,192);force=0;
 }
 if(g->screen==SCREEN_BLIND&&last_screen!=SCREEN_BLIND)dreamlatro_vmu_event(g->blind_type==BLIND_BOSS?VMU_EVENT_BOSS_START:VMU_EVENT_BLIND_START);
 if(g->screen==SCREEN_BLIND&&last_round!=g->round_state){
   if(g->round_state==ROUND_CLEARED)dreamlatro_vmu_event(VMU_EVENT_BLIND_CLEAR);
   if(g->round_state==ROUND_FAILED)dreamlatro_vmu_event(VMU_EVENT_RUN_OVER);
 }
 if(g->screen==SCREEN_BLIND&&g->round_state==ROUND_PLAYING&&g->hands_left==1&&last_hands!=1)dreamlatro_vmu_event(VMU_EVENT_LAST_HAND);
 last_screen=g->screen;last_round=g->round_state;last_hands=g->hands_left;
}
void dreamlatro_vmu_clear(void){maple_device_t *d=maple_enum_type(0,MAPLE_FUNC_LCD);if(d){vmufb_clear(&fb);vmufb_present(&fb,d);}force=1;}
