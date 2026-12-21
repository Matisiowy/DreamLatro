#ifndef DL_RNG_H
#define DL_RNG_H
#include <stdint.h>
typedef struct {uint32_t deck,shop;} RunRng;
void run_rng_seed(uint32_t seed);
RunRng run_rng_state(void);
void run_rng_restore(RunRng state);
uint32_t run_rng_deck(unsigned bound);
uint32_t run_rng_shop(unsigned bound);
uint32_t run_random_seed(void);
#endif
