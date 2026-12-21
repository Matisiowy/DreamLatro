#include "save.h"
#include <string.h>
static unsigned char data[4][4096];static size_t exists[4];
int mock_save_fail;
int save_storage_present(void){return 1;}
int storage_read_blob(int slot,void *out,size_t n){if(slot<0||slot>=4||exists[slot]!=n)return 0;memcpy(out,data[slot],n);return 1;}
int storage_write_blob(int slot,const void *in,size_t n){if(mock_save_fail||slot<0||slot>=4||n>sizeof data[slot])return 0;memcpy(data[slot],in,n);exists[slot]=n;return 1;}
int save_storage_read(int slot,RunSave *out){return storage_read_blob(slot,out,sizeof *out);}
int save_storage_write(int slot,const RunSave *in){return storage_write_blob(slot,in,sizeof *in);}
void mock_save_corrupt(int slot){if(exists[slot])data[slot][exists[slot]-1]^=1;}
