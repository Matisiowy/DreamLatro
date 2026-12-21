#ifndef DREAMLATRO_VMU_H
#define DREAMLATRO_VMU_H

#include "game.h"

typedef enum {
    VMU_EVENT_SELECT = 0,
    VMU_EVENT_BUY,
    VMU_EVENT_REROLL,
    VMU_EVENT_BLIND_START,
    VMU_EVENT_BOSS_START,
    VMU_EVENT_BLIND_CLEAR,
    VMU_EVENT_LAST_HAND,
    VMU_EVENT_RUN_OVER
} DreamLatroVmuEvent;

void dreamlatro_vmu_init(void);
void dreamlatro_vmu_update(const Game *game);
void dreamlatro_vmu_event(DreamLatroVmuEvent event);
void dreamlatro_vmu_clear(void);

#endif
