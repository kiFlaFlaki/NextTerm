#include "platform.h"
#define UNKNOWN_SIZE 0xffffffffUL
#ifdef __SDCC
#pragma codeseg PAGE_20
#endif
/* ZFILE information contains size, mtime, mode, serial, files left and bytes left. */
static uint32_t znumber(const uint8_t **offset) NEXT_FASTCALL {
    uint32_t value=0;const uint8_t *p=*offset;
    while(*p==' ')p++;
    if(*p<'0'||*p>'9')return UNKNOWN_SIZE;
    do{
        uint8_t digit=*p++-'0';
        if(value>429496729UL||(value==429496729UL&&digit>5))return UNKNOWN_SIZE;
        value=value*10+digit;
    }while(*p>='0'&&*p<='9');
    *offset=p;return value;
}
extern uint32_t batch_done,batch_total,batch_files,z_filesize;
extern unsigned batch_completed;
void z_metadata_decode(const uint8_t *p) NEXT_FASTCALL {
    uint8_t i;uint32_t left;
    z_filesize=znumber(&p);
    if(z_filesize==UNKNOWN_SIZE)return;
    for(i=0;i<3;i++){
        while(*p==' ')p++;
        while(*p&&*p!=' ')p++;
    }
    left=znumber(&p);
    if(batch_files==UNKNOWN_SIZE&&left!=UNKNOWN_SIZE&&left&&left<=UNKNOWN_SIZE-batch_completed)batch_files=left+batch_completed;
    left=znumber(&p);
    if(batch_total==UNKNOWN_SIZE&&left!=UNKNOWN_SIZE&&left>=z_filesize&&left+batch_done>=left)batch_total=left+batch_done;
}
