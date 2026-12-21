#ifndef DL_CONTENT_H
#define DL_CONTENT_H
#include "types.h"
#define ORIGIN_COUNT 8
#define DIFFICULTY_COUNT 4
#define BOSS_COUNT 8
#define MISSION_ANTE 8
#define SCORE_CAP 1000000000
#define MAX_ANTE 40
#define MAX_UPGRADE 5
#define MAX_HAND_LEVEL 12
typedef struct {const char *name,*desc;int hands,discards,money,chip,mult,interest;} Origin;
extern const Origin origins[ORIGIN_COUNT];
extern const char *difficulty_names[DIFFICULTY_COUNT];
extern const char *boss_names[BOSS_COUNT],*boss_desc[BOSS_COUNT];
int score_product(int a,int b);
int score_add(int a,int b);
int run_target(int ante,int blind,int difficulty,int boss);
int boss_for(unsigned seed,int ante);
#endif
