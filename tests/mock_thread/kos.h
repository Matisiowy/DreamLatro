#pragma once
#include <pthread.h>
#include <stdlib.h>
#include <time.h>
typedef pthread_mutex_t mutex_t;
#define MUTEX_INITIALIZER PTHREAD_MUTEX_INITIALIZER
#define mutex_lock pthread_mutex_lock
#define mutex_unlock pthread_mutex_unlock
typedef pthread_t kthread_t;
static inline kthread_t *thd_create(int detach,void *(*f)(void*),void *arg){
 (void)detach;kthread_t *t=malloc(sizeof *t);if(!t||pthread_create(t,NULL,f,arg)){free(t);return NULL;}return t;
}
static inline int thd_join(kthread_t *t,void **result){int r=pthread_join(*t,result);free(t);return r;}
static inline void thd_sleep(int ms){struct timespec t={ms/1000,(ms%1000)*1000000L};nanosleep(&t,NULL);}
