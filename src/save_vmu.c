#include "save.h"
#include <kos.h>
#include <dc/maple.h>
#include <dc/vmufs.h>
#include <dc/vmu_pkg.h>
#include <stdlib.h>
#include <string.h>
static maple_device_t *device(void){return maple_enum_type(0,MAPLE_FUNC_MEMCARD);}
static const char *name(int slot){static const char *names[]={"DLATR10A","DLATR10B","DLPROF1A","DLPROF1B"};return names[slot];}
int save_storage_present(void){return device()!=NULL;}
int storage_read_blob(int slot,void *out,size_t size){
 if(slot<0||slot>=4)return 0;
 maple_device_t *d=device();void *buf=NULL;int len=0;
 if(!d||vmufs_read(d,name(slot),&buf,&len)<0)return 0;
 vmu_pkg_t pkg;int ok=0;
 if(len>=128&&vmu_pkg_parse(buf,len,&pkg)==0&&pkg.data_len==(int)size&&!strncmp(pkg.app_id,"DREAMLATRO",10)){memcpy(out,pkg.data,size);ok=1;}
 free(buf);return ok;
}
int storage_write_blob(int slot,const void *in,size_t size){
 if(slot<0||slot>=4)return 0;
 maple_device_t *d=device();if(!d)return 0;
 vmu_pkg_t pkg;memset(&pkg,0,sizeof pkg);
 strcpy(pkg.desc_short,"DREAMLATRO");
 strcpy(pkg.desc_long,slot<2?"DreamLatro 1.0 run":"DreamLatro 1.0 profile");
 strcpy(pkg.app_id,"DREAMLATRO");
 static uint8_t icon[512];memset(icon,0,sizeof icon);
 for(int y=0;y<32;y++)for(int x=0;x<32;x+=2){
  unsigned p[2];for(int i=0;i<2;i++){int xx=x+i;int a=abs(xx-15),b=abs(y-15);p[i]=(a+b<12)?2:(a+b<15?1:0);if((xx==12||xx==19)&&y>=11&&y<=16)p[i]=3;}
  icon[y*16+x/2]=(p[0]<<4)|p[1];
 }
 pkg.icon_cnt=1;pkg.icon_pal[0]=0xf124;pkg.icon_pal[1]=0xf49a;pkg.icon_pal[2]=0xffc7;pkg.icon_pal[3]=0xf124;pkg.icon_data=icon;
 pkg.data_len=(int)size;pkg.data=(const uint8_t*)in;
 uint8_t *buf=NULL;int len=0;if(vmu_pkg_build(&pkg,&buf,&len)<0)return 0;
 int ok=vmufs_write(d,name(slot),buf,len,VMUFS_OVERWRITE)==0;free(buf);return ok;
}

int save_storage_read(int slot,RunSave *out){return storage_read_blob(slot,out,sizeof *out);}
int save_storage_write(int slot,const RunSave *in){return storage_write_blob(slot,in,sizeof *in);}
