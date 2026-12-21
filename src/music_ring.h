#ifndef DL_MUSIC_RING_H
#define DL_MUSIC_RING_H
#include <stddef.h>
#include <string.h>
#define MUSIC_RING_CAP (256u*1024u)
typedef struct { unsigned char data[MUSIC_RING_CAP]; size_t read,write,used; } MusicRing;
/* Caller holds mutex; operations never perform file I/O. */
static inline void music_ring_reset(MusicRing *r){r->read=r->write=r->used=0;}
static inline size_t music_ring_write(MusicRing *r,const void *src,size_t n){
 if(n>MUSIC_RING_CAP-r->used)n=MUSIC_RING_CAP-r->used;
 size_t a=MUSIC_RING_CAP-r->write;if(a>n)a=n;
 memcpy(r->data+r->write,src,a);memcpy(r->data,(const unsigned char*)src+a,n-a);
 r->write=(r->write+n)%MUSIC_RING_CAP;r->used+=n;return n;
}
static inline size_t music_ring_read(MusicRing *r,void *dst,size_t n){
 if(n>r->used)n=r->used;
 size_t a=MUSIC_RING_CAP-r->read;if(a>n)a=n;
 memcpy(dst,r->data+r->read,a);memcpy((unsigned char*)dst+a,r->data,n-a);
 r->read=(r->read+n)%MUSIC_RING_CAP;r->used-=n;return n;
}
#endif
