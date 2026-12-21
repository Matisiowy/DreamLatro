#include "rng.h"
#include <time.h>
static RunRng r={0x91e10da5u,0x23132abdu};
static uint32_t mix(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return x?x:1;}
void run_rng_seed(uint32_t seed){r.deck=mix(seed^0x91e10da5u);r.shop=mix(seed^0x23132abdu);}
RunRng run_rng_state(void){return r;}
void run_rng_restore(RunRng state){r=state;}
static uint32_t next(uint32_t *p){uint32_t x=*p;x^=x<<13;x^=x>>17;x^=x<<5;return *p=x;}
static uint32_t bounded(uint32_t *p,unsigned n){if(n<2)return 0;uint32_t x,threshold=(uint32_t)(-n)%n;do{x=next(p);}while(x<threshold);return x%n;}
uint32_t run_rng_deck(unsigned n){return bounded(&r.deck,n);}
uint32_t run_rng_shop(unsigned n){return bounded(&r.shop,n);}
uint32_t run_random_seed(void){static uint32_t counter=0;return mix((uint32_t)time(NULL)^(uint32_t)clock()^(++counter*0x9e3779b9u));}
