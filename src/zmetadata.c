#include "platform.h"
#include <string.h>
#include "format.h"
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
    if((!batch_completed||batch_files==UNKNOWN_SIZE)&&left!=UNKNOWN_SIZE&&left&&left<=UNKNOWN_SIZE-batch_completed)batch_files=left+batch_completed;
    left=znumber(&p);
    if((!batch_completed||batch_total==UNKNOWN_SIZE)&&left!=UNKNOWN_SIZE&&left>=z_filesize&&left+batch_done>=left)batch_total=left+batch_done;
}

/* Mystic and some other BBSes describe the batch before starting ZMODEM.
   Older senders omit the optional remaining-files/bytes metadata. */
static uint32_t announced_number(const uint8_t *p) NEXT_FASTCALL {
    uint32_t value=0;
    while(*p&&*p!=13&&*p!=10&&(*p<'0'||*p>'9'))p++;
    if(*p<'0'||*p>'9')return UNKNOWN_SIZE;
    while((*p>='0'&&*p<='9')||*p==','){
        if(*p!=','){
            uint8_t digit=*p-'0';
            if(value>429496729UL||(value==429496729UL&&digit>5))return UNKNOWN_SIZE;
            value=value*10+digit;
        }
        p++;
    }
    return value;
}
void z_batch_hints(const uint8_t *p) NEXT_FASTCALL {
    const uint8_t *start;
    uint32_t files=UNKNOWN_SIZE,total=UNKNOWN_SIZE;
    while(*p){
        start=p;
        if(*p=='F'&&!strncmp((const char*)p,"Files in Batch",14)){
            files=announced_number(p+14);total=UNKNOWN_SIZE;
        }else if(*p=='B'&&!strncmp((const char*)p,"Batch Size",10)){
            total=announced_number(p+10);
        }
        p=start+1;
    }
    if(files!=UNKNOWN_SIZE&&files&&total!=UNKNOWN_SIZE){batch_files=files;batch_total=total;}
}

/* Prepare both progress lines in scratch RAM before enabling interrupts and
   rendering them on the terminal. The file data has already been written. */
static char *z_bar(char *out,uint32_t done,uint32_t total){
    uint8_t i,filled=0;
    *out++='[';
    if(total!=UNKNOWN_SIZE){
        if(done>=total)filled=16;
        else filled=done/((total>>4)+1);
    }
    for(i=0;i<16;i++)*out++=i<filled?219:176;
    out=format_number(format_text(out,"] "),done,0);*out++='/';
    if(total==UNKNOWN_SIZE)*out++='?';else out=format_number(out,total,0);
    return format_text(out," B");
}
void z_render_progress(char *out,uint32_t pos){
    uint32_t done=batch_done+pos;
    if(done<batch_done)done=UNKNOWN_SIZE;
    out=z_bar(format_text(out,"\033[A\rFile  "),pos,z_filesize);
    out=z_bar(format_text(out,"\033[K\r\nBatch "),done,batch_total);
    out=format_number(format_text(out,"  Files "),batch_completed,0);*out++='/';
    if(batch_files==UNKNOWN_SIZE)*out++='?';else out=format_number(out,batch_files,0);
    format_text(out,"\033[K");
}
