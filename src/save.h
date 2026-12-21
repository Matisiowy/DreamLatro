#ifndef DL_SAVE_H
#define DL_SAVE_H
#include "game.h"
#include "rng.h"
#include <stddef.h>
typedef struct {uint32_t magic,version,size,generation;Game game;RunRng rng;uint32_t crc;} RunSave;
int save_encode(RunSave *out,const Game *g,uint32_t generation);
int save_decode(const RunSave *in,Game *g,RunRng *rng);
int save_storage_read(int slot,RunSave *out);
int save_storage_write(int slot,const RunSave *in);
int save_storage_present(void);
int storage_read_blob(int slot,void *out,size_t size);
int storage_write_blob(int slot,const void *in,size_t size);
void save_init(void);
int save_continue(Game *g);
int save_now(const Game *g);
void save_tick(const Game *g);
int save_available(void);
const char *save_status(void);
extern int session_paused;
#endif
