#pragma once
#include <stddef.h>
#include <stdint.h>
typedef void *pvr_ptr_t;
typedef struct {uint32_t cmd,mode1,mode2,mode3; uintptr_t address; unsigned w,h;} pvr_poly_hdr_t;
typedef pvr_poly_hdr_t pvr_poly_ic_hdr_t,pvr_sprite_hdr_t;
typedef struct {uint32_t mode2_0,mode3_0,mode2_1,mode3_1;} pvr_poly_mod_hdr_t;
typedef struct {unsigned flags; float x,y,z,u,v; uint32_t argb,oargb;} pvr_vertex_t;
typedef struct {struct {int src,dst;} blend;struct{int env;}txr;uintptr_t address;unsigned w,h;} pvr_poly_cxt_t;
#define PVR_LIST_OP_POLY 0
#define PVR_LIST_TR_POLY 2
#define PVR_TXRFMT_ARGB4444 0
#define PVR_TXRFMT_TWIDDLED 0
#define PVR_FILTER_NONE 0
#define PVR_FILTER_BILINEAR 1
#define PVR_BLEND_SRCALPHA 1
#define PVR_BLEND_INVSRCALPHA 2
#define PVR_TXRENV_MODULATEALPHA 3
#define PVR_CMD_VERTEX 0xe0000000
#define PVR_CMD_VERTEX_EOL 0xf0000000
#define PVR_TEXTURE_MODULO 0
#define PVR_SET(x,y) ((void)(x),(void)(y))
void pvr_init_defaults(void);
void pvr_wait_ready(void);
void pvr_scene_begin(void);
void pvr_scene_finish(void);
void pvr_list_begin(int);
void pvr_list_finish(void);
pvr_ptr_t pvr_mem_malloc(size_t);
void pvr_mem_free(pvr_ptr_t);
void pvr_txr_load(const void*,pvr_ptr_t,size_t);
void pvr_poly_cxt_txr(pvr_poly_cxt_t*,int,int,unsigned,unsigned,pvr_ptr_t,int);
void pvr_poly_compile(pvr_poly_hdr_t*,pvr_poly_cxt_t*);
void pvr_prim(const void*,size_t);
