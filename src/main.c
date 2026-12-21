#include <kos.h>
#include <dc/maple.h>
#include <dc/maple/controller.h>
#include "game.h"
#include "renderer.h"
#include "vmu.h"
#include "audio.h"
#include "save.h"
#include "profile.h"
#include "deluxe.h"
KOS_INIT_FLAGS(INIT_DEFAULT);
static void input(Game *g,uint32_t p){
 if(session_paused){
  if(p&(CONT_B|CONT_START)){session_paused=0;deluxe_open();}
  else if(p&CONT_DPAD_LEFT)deluxe_cycle(-1);
  else if(p&CONT_DPAD_RIGHT)deluxe_cycle(1);
  else if(p&CONT_DPAD_UP)deluxe_move(g,-1);
  else if(p&CONT_DPAD_DOWN)deluxe_move(g,1);
  else if(deluxe_panel){
   if(p&CONT_A)deluxe_action(g);
   else if(p&CONT_X)deluxe_alt(g);
   else if(p&CONT_Y)save_now(g);
  }else if(p&CONT_A)session_paused=0;
  else if(p&CONT_X)save_now(g);
  else if(p&CONT_Y){if(save_now(g)){session_paused=0;game_init(g);}}
  return;
 }
 if((p&CONT_START)&&(g->screen==SCREEN_BLIND||g->screen==SCREEN_SHOP||g->screen==SCREEN_BLIND_SELECT)&&g->scoring.phase==SCORE_IDLE){session_paused=1;deluxe_open();return;}
 if(g->screen==SCREEN_SEED){
  if(p&CONT_DPAD_LEFT)game_seed_move(g,-1);
  if(p&CONT_DPAD_RIGHT)game_seed_move(g,1);
  if(p&CONT_DPAD_UP)game_seed_adjust(g,1);
  if(p&CONT_DPAD_DOWN)game_seed_adjust(g,-1);
  if(p&CONT_X)game_discard(g);
  else if(p&CONT_A)game_toggle_card(g);
  else if(p&CONT_B)game_back(g);
  return;
 }
 if(p&CONT_DPAD_UP){if(g->screen==SCREEN_OPTIONS)audio_option_move(-1);else game_move_up(g);}
 if(p&CONT_DPAD_DOWN){if(g->screen==SCREEN_OPTIONS)audio_option_move(1);else game_move_down(g);}
 if(p&CONT_DPAD_LEFT){if(g->screen==SCREEN_OPTIONS)audio_option_adjust(-1);else game_move_left(g);}
 if(p&CONT_DPAD_RIGHT){if(g->screen==SCREEN_OPTIONS)audio_option_adjust(1);else game_move_right(g);}
 if(p&CONT_A){if(g->screen==SCREEN_MENU&&g->menu_cursor==1)save_continue(g);else if(g->screen==SCREEN_BLIND_SELECT)game_blind_select_confirm(g);else game_toggle_card(g);}
 else if(p&CONT_B){if(g->screen==SCREEN_OPTIONS)profile_settings();if(g->screen==SCREEN_VICTORY){if(g->run_finished||save_now(g)){profile_flush();game_init(g);}}else game_back(g);}
 else if(p&CONT_X)game_discard(g);
 else if(p&CONT_Y)game_play(g);
}
int main(int argc,char **argv){
 (void)argc;(void)argv;renderer_init();audio_init();Game g;game_init(&g);save_init();profile_init();dreamlatro_vmu_init();uint32_t old=0;
 while(1){
  maple_device_t *d=maple_enum_type(0,MAPLE_FUNC_CONTROLLER);
  cont_state_t *s=d?maple_dev_status(d):NULL;
  uint32_t buttons=s?s->buttons:0;input(&g,buttons&~old);old=buttons;
  if(!session_paused)deluxe_update(&g);
  audio_poll();if(!session_paused){save_tick(&g);profile_tick(&g);}audio_poll();
  dreamlatro_vmu_update(&g);renderer_draw(&g);
 }
}
