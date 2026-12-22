#include "platform.h"
#include "history.h"
#include <arch/zxn/esxdos.h>
#include <intrinsic.h>
#include <string.h>

static uint32_t end,used,view_pos,cache_pos,write_start;
uint8_t history_base_page=32;
static uint16_t pending;
static __at (0x5a00) uint8_t write_cache[256];
static uint8_t col,pending_cr,cache_valid,browsing;
static __at (0x5600) uint8_t cache[256];
static __at (0x5700) char row_text[81];

static void flush(void){
    uint8_t mmu;
    unsigned n,room,done=0;
    while(done<pending){
        room=8192-(unsigned)(write_start&8191);
        n=pending-done;if(n>room)n=room;
        uart_pump();mmu=reg_read(0x51);intrinsic_di();
        reg_write(0x51,history_base_page+((write_start>>13)&63));
        memcpy((void*)(0x2000+(unsigned)(write_start&8191)),write_cache+done,n);
        reg_write(0x51,mmu);intrinsic_ei();uart_pump();
        write_start+=n;done+=n;
    }
    pending=0;cache_valid=0;
}
static void put(uint8_t c){
    if(!pending)write_start=end;
    write_cache[pending++]=c;
    end++;
    if(used<HISTORY_CAPACITY)used++;
    if(pending==sizeof(write_cache))flush();
}
static void newline(void){
    put(13);put(10);col=0;pending_cr=0;
}
void history_char(uint8_t c) NEXT_FASTCALL{
    if(c>=32&&c!=127){
        if(col==COLS||(pending_cr&&col))newline();
        pending_cr=0;put(c);col++;return;
    }
    switch(c){
    case 13:pending_cr=1;break;
    case 10:case 11:newline();break;
    case 12:if(col)newline();break;
    case 8:
        if(col&&used&&!pending_cr){end--;used--;col--;if(pending)pending--;}
        break;
    case 9:do{history_char(' ');}while(col%8);break;
    }
}
void history_clear(void){end=used=view_pos=0;pending=0;col=pending_cr=cache_valid=0;}
uint32_t history_size(void){return used;}
uint8_t history_viewing(void){return browsing;}
static uint32_t oldest(void){return end-used;}

/* Read an aligned block into ordinary RAM; no DOS calls while ROM is paged out. */
static void read_block(uint32_t p,void *dst,unsigned n){
    uint8_t mmu=reg_read(0x51);
    uart_pump();intrinsic_di();
    reg_write(0x51,history_base_page+((p>>13)&63));
    memcpy(dst,(void*)(0x2000+(unsigned)(p&8191)),n);
    reg_write(0x51,mmu);intrinsic_ei();uart_pump();
}
static uint8_t get(uint32_t p){
    uint32_t block=p&0xffffff00UL;
    if(!cache_valid||cache_pos!=block){
        read_block(block,cache,sizeof(cache));cache_pos=block;cache_valid=1;
    }
    return cache[(uint8_t)p];
}
/* Copy the end of the received text into a caller's transfer buffer.
   The read cache is available as filename scratch until reception resumes. */
void history_recent(uint8_t *dst) NEXT_FASTCALL {
    unsigned n=used<1023?(unsigned)used:1023;
    uint32_t p=end-n;
    flush();
    while(n--)*dst++=get(p++);
    *dst=0;cache_valid=0;
}
static uint32_t previous(uint32_t p){
    uint32_t first=oldest();
    if(p!=first)p--;
    while(p!=first&&get(p-1)!=10)p--;
    return p;
}
static uint32_t next(uint32_t p){
    while(p!=end)if(get(p++)==10)break;
    return p;
}
static uint32_t last_page(void){
    uint32_t p=end;unsigned i;
    for(i=0;i<ROWS;i++)p=previous(p);
    return p;
}
static void draw(void){
    uint32_t p=view_pos;uint8_t row,n,c;
    cache_valid=0;
    if(p-oldest()>used)p=view_pos=oldest();
    for(row=0;row<ROWS;row++){
        n=0;
        while(p!=end){
            c=get(p++);
            if(c==10)break;
            if(c>=32&&n<COLS) row_text[n++]=c;
        }
        row_text[n]=0;video_view_line(row,row_text);
    }
}
void history_begin(void){
    flush();video_view_begin();browsing=1;cache_valid=0;view_pos=last_page();draw();
}
void history_end(void){browsing=0;video_view_end();}
uint8_t history_key(int k) NEXT_FASTCALL{
    uint8_t n;
    uint32_t limit;
    if(k==KEY_BBS_PAGE_UP)k=KEY_PAGE_UP;
    if(k==KEY_BBS_PAGE_DOWN)k=KEY_PAGE_DOWN;
    if(k==KEY_MENU||k==KEY_BREAK||k==27||k==13)return 0;
    if(k!=KEY_UP&&k!=KEY_DOWN&&k!=KEY_PAGE_UP&&k!=KEY_PAGE_DOWN)return 1;
    flush();cache_valid=0;
    if(view_pos-oldest()>used)view_pos=oldest();
    n=(k==KEY_PAGE_UP||k==KEY_PAGE_DOWN)?ROWS:1;
    if(k==KEY_PAGE_UP||k==KEY_UP)while(n--)view_pos=previous(view_pos);
    else{
        limit=last_page();
        while(n--&&view_pos!=limit)view_pos=next(view_pos);
        if(view_pos-oldest()>limit-oldest())view_pos=limit;
    }
    draw();return 1;
}
int history_save(const char *name) NEXT_FASTCALL{
    uint8_t f=esx_f_open(name,ESX_MODE_WRITE|ESX_MODE_OPEN_CREAT_NOEXIST);
    uint32_t p=oldest(),left=used;
    uint16_t n,room;
    /* Transfer buffer is unused during the save operation. */
    void *buf=(void*)0x6900;
    if(f==255)return 0;
    flush();
    while(left){
        room=8192-(unsigned)(p&8191);n=room<1024?room:1024;
        if(left<n)n=left;
        read_block(p,buf,n);
        if(esx_f_write(f,buf,n)!=n){
            esx_f_close(f);esx_f_unlink(name);return 0;
        }
        p+=n;left-=n;uart_pump();
    }
    if(esx_f_close(f)){esx_f_unlink(name);return 0;}
    return 1;
}
