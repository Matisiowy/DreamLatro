#include "texture.h"
#include <kos.h>
#include <dc/pvr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "file_dctex.h"
#include "generated/cards_atlas.h"
#include "generated/jokers_atlas.h"
#include "generated/menu_atlas_v2.h"
#include "generated/rework_menu.h"

extern uint8_t cards_atlas_dt[], jokers_atlas_dt[], rework_menu_dt[], rework_ui_dt[], backdrop_dt[];
typedef struct { const uint8_t *data; unsigned w,h; pvr_ptr_t vram; pvr_poly_hdr_t hdr; } Page;
enum { UI, CARDS, JOKERS, MENU, BACKDROP, PAGE_COUNT };
static Page pages[PAGE_COUNT] = {
    {rework_ui_dt,512,512,NULL}, {cards_atlas_dt,CARD_ATLAS_W,CARD_ATLAS_H,NULL},
    {jokers_atlas_dt,JOKER_ATLAS_W,JOKER_ATLAS_H,NULL},
    {rework_menu_dt,REWORK_MENU_W,REWORK_MENU_H_PIXELS,NULL}, {backdrop_dt,512,256,NULL}
};
static int load(int i) {
    Page *p=&pages[i];
    if(p->vram) return 1;
    const fDtHeader *h=(const fDtHeader *)p->data;
    size_t bytes=p->w*p->h*2;
    if(!fDtValidateHeader(h) || fDtGetWidth(h)!=p->w || fDtGetHeight(h)!=p->h ||
        fDtGetHeaderSize(h)!=32 || fDtGetTextureSize(h)!=bytes ||
        fDtGetPixelFormat(h)!=FDT_FMT_ARGB4444 ||
        !(h->pvr_type & (1u<<FDT_NOT_TWIDDLED_SHIFT))) {
        printf("Invalid rework texture %d\n",i); return 0;
    }
    p->vram=pvr_mem_malloc(bytes);
    if(!p->vram) {printf("Not enough VRAM for page %d (%lu bytes)\n",i,(unsigned long)bytes);return 0;}
    pvr_txr_load(fDtGetPvrTexData(h),p->vram,bytes);
    pvr_poly_cxt_t cxt;
    pvr_poly_cxt_txr(&cxt,PVR_LIST_TR_POLY,PVR_TXRFMT_ARGB4444|PVR_TXRFMT_TWIDDLED,
                     p->w,p->h,p->vram,i==BACKDROP?PVR_FILTER_BILINEAR:PVR_FILTER_NONE);
    cxt.blend.src=PVR_BLEND_SRCALPHA;
    cxt.blend.dst=PVR_BLEND_INVSRCALPHA;
    cxt.txr.env=PVR_TXRENV_MODULATEALPHA;
    pvr_poly_compile(&p->hdr,&cxt);
    fDtSetTAParameters(&p->hdr,h,p->vram);
    printf("Texture %d: %ux%u, %lu bytes\n",i,p->w,p->h,(unsigned long)bytes);
    return 1;
}
static void unload(int i) {
    if(pages[i].vram) {pvr_mem_free(pages[i].vram);pages[i].vram=NULL;}
}
int texture_menu_ready(void) {return pages[UI].vram && pages[MENU].vram && pages[BACKDROP].vram;}
int texture_cards_ready(void) {return pages[CARDS].vram!=NULL;}
int texture_jokers_ready(void) {return pages[JOKERS].vram!=NULL;}
int texture_load_menu(void) {
    if(texture_menu_ready())return 1;
    pvr_wait_ready();
    unload(CARDS);unload(JOKERS);unload(MENU);
    if(load(UI)&&load(MENU)&&load(BACKDROP))return 1;
    unload(MENU);return 0;
}
int texture_load_game(void) {
    if(pages[UI].vram&&pages[BACKDROP].vram&&texture_cards_ready()&&texture_jokers_ready())return 1;
    pvr_wait_ready();
    unload(MENU);unload(CARDS);unload(JOKERS);
    if(load(UI)&&load(CARDS)&&load(JOKERS)&&load(BACKDROP))return 1;
    unload(CARDS);unload(JOKERS);return 0;
}
int texture_init(void) {return texture_load_menu();}
void texture_shutdown(void) {pvr_wait_ready();for(int i=0;i<PAGE_COUNT;i++)unload(i);}

/* Single ordered translucent sprite queue; no direct submits from screens. */
typedef struct {float x,y,w,h,z,u0,v0,u1,v1; uint32_t color; unsigned page,seq;float angle;} Quad;
#define MAX_QUADS 2048
static Quad queue[MAX_QUADS];
static unsigned count;
static int overflow_reported;
void sprite_begin(void){count=0;}
static void quad(unsigned p,float x,float y,float w,float h,float z,float u0,float v0,float u1,float v1,uint32_t color) {
    if(p>=PAGE_COUNT||!pages[p].vram||w<=0||h<=0)return;
    if(count==MAX_QUADS){if(!overflow_reported){puts("Sprite queue overflow");overflow_reported=1;}return;}
    queue[count]=(Quad){x,y,w,h,z,u0,v0,u1,v1,color,p,count};count++;
}
static int compare(const void *a,const void *b) {
    const Quad *x=a,*y=b;
    if(x->z<y->z)return -1;
    if(x->z>y->z)return 1;
    return (x->seq>y->seq)-(x->seq<y->seq);
}
void sprite_flush(void) {
    qsort(queue,count,sizeof(Quad),compare);
    int last=-1;
    for(unsigned i=0;i<count;i++){
        const Quad *q=&queue[i];
        if(last!=(int)q->page){pvr_prim(&pages[q->page].hdr,sizeof(pvr_poly_hdr_t));last=q->page;}
        /* Strictly increasing reciprocal depth; equal-layer sprites preserve submission order. */
        pvr_vertex_t v={0};v.flags=PVR_CMD_VERTEX;v.z=1.0f+i*0.001f;v.argb=q->color;
        float ca=q->angle==0?1:cosf(q->angle),sa=q->angle==0?0:sinf(q->angle);
        for(unsigned j=0;j<4;j++){
            float dx=((j&1)?.5f:-.5f)*q->w,dy=((j&2)?.5f:-.5f)*q->h;
            if(q->angle==0){v.x=q->x+((j&1)?q->w:0);v.y=q->y+((j&2)?q->h:0);}
            else {v.x=q->x+q->w*.5f+dx*ca-dy*sa;v.y=q->y+q->h*.5f+dx*sa+dy*ca;}
            v.u=(j&1)?q->u1:q->u0;v.v=(j&2)?q->v1:q->v0;
            v.flags=j==3?PVR_CMD_VERTEX_EOL:PVR_CMD_VERTEX;pvr_prim(&v,sizeof(v));
        }
    }
}
void texture_draw_card_tinted(int id,float x,float y,float w,float h,float z,uint32_t color){
    if(id<0||id>=CARD_ATLAS_COUNT)return;
    const CardSpriteUV *a=&g_card_sprite_uv[id];quad(CARDS,x,y,w,h,z,a->u0,a->v0,a->u1,a->v1,color);
}
void texture_draw_card(int id,float x,float y,float w,float h,float z){texture_draw_card_tinted(id,x,y,w,h,z,0xffffffff);}
void texture_draw_card_rotated(int id,float x,float y,float w,float h,float z,float angle,uint32_t color){
    unsigned before=count;texture_draw_card_tinted(id,x,y,w,h,z,color);
    if(count>before)queue[count-1].angle=angle;
}
void texture_draw_joker(int id,float x,float y,float w,float h,float z){
    if(id<0||id>=JOKER_ATLAS_COUNT)return;
    const JokerSpriteUV *a=&g_joker_sprite_uv[id];quad(JOKERS,x,y,w,h,z,a->u0,a->v0,a->u1,a->v1,0xffffffff);
}
void texture_draw_joker_rotated(int id,float x,float y,float w,float h,float z,float angle){
    unsigned before=count;texture_draw_joker(id,x,y,w,h,z);
    if(count>before)queue[count-1].angle=angle;
}
void texture_draw_menu_sprite(int id,float x,float y,float w,float h,float z){
    if(id<0||id>=MENU_SPRITE_COUNT)return;
    const UiRegion *a=&menu_regions[id];
    quad(MENU,x,y,w,h,z,(a->x+.5f)/REWORK_MENU_W,(a->y+.5f)/REWORK_MENU_H_PIXELS,
         (a->x+a->w-.5f)/REWORK_MENU_W,(a->y+a->h-.5f)/REWORK_MENU_H_PIXELS,0xffffffff);
}
static void region(float sx,float sy,float sw,float sh,float x,float y,float w,float h,float z,uint32_t color) {
    const float k=1.0f/REWORK_ATLAS_SIZE;
    quad(UI,x,y,w,h,z,(sx+.5f)*k,(sy+.5f)*k,(sx+sw-.5f)*k,(sy+sh-.5f)*k,color);
}
void ui_sprite(UiSprite id,float x,float y,float w,float h,float z,uint32_t color) {
    if(id<0||id>=UI_COUNT)return;
    const UiRegion *r=&ui_regions[id];region(r->x,r->y,r->w,r->h,x,y,w,h,z,color);
}
void ui_panel(UiSprite id,float x,float y,float w,float h,float z) {
    if(id<0||id>=UI_COUNT||w<=0||h<=0)return;
    const UiRegion *r=&ui_regions[id];
    const float b=8;
    float bx=w<2*b?w/2:b,by=h<2*b?h/2:b;
    float sx[]={r->x,r->x+b,r->x+r->w-b,r->x+r->w};
    float sy[]={r->y,r->y+b,r->y+r->h-b,r->y+r->h};
    float dx[]={x,x+bx,x+w-bx,x+w},dy[]={y,y+by,y+h-by,y+h};
    for(int j=0;j<3;j++)for(int i=0;i<3;i++)
        region(sx[i],sy[j],sx[i+1]-sx[i],sy[j+1]-sy[j],dx[i],dy[j],dx[i+1]-dx[i],dy[j+1]-dy[j],z,0xffffffff);
}
float ui_text_width(const char *s,float height){return strlen(s)*height*0.64f;}
void ui_text(float x,float y,const char *s,float height,float z,uint32_t color){
    for(;*s;s++,x+=height*.64f) {
        unsigned c=(unsigned char)*s;
        if(c==' ')continue;
        if(c>=128||!ui_glyphs[c].w)c='?';
        const UiRegion *r=&ui_glyphs[c];
        region(r->x,r->y,r->w,r->h,x,y,height*.64f,height,z,color);
    }
}
/* Clip scrolling tiles against the framebuffer, with corresponding UV clipping. */
void ui_background_scroll(float dx,float dy,uint32_t color){
    const UiRegion *r=&ui_regions[UI_BACKGROUND];float k=1.0f/REWORK_ATLAS_SIZE;
    for(float y=-dy;y<480;y+=96)for(float x=-dx;x<640;x+=128){
        float l=x<0?0:x,t=y<0?0:y,rr=x+128>640?640:x+128,bb=y+96>480?480:y+96;
        if(rr<=l||bb<=t)continue;
        float u0=(r->x+.5f+(l-x)/128*(r->w-1))*k,u1=(r->x+.5f+(rr-x)/128*(r->w-1))*k;
        float v0=(r->y+.5f+(t-y)/96*(r->h-1))*k,v1=(r->y+.5f+(bb-y)/96*(r->h-1))*k;
        quad(UI,l,t,rr-l,bb-t,0,u0,v0,u1,v1,color);
    }
}

void texture_backdrop(float phase,uint32_t color){
 float u=.055f+.045f*sinf(phase),v=.055f+.045f*cosf(phase*.71f);
 quad(BACKDROP,0,0,640,480,0,u,v,u+.88f,v+.88f,color);
}
