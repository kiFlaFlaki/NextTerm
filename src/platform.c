#include "platform.h"
#include <z80.h>
#include <intrinsic.h>
#include <arch/zxn/esxdos.h>
#include <string.h>
#include "font.h"
#include "history.h"
extern uint8_t uart_page_mask;

static uint8_t page,viewing;
static volatile uint8_t original_mmu;
extern void video_repeat_pair(void *address,unsigned remaining_bytes);
static __at (0x6d00) uint16_t colors[128][2];
static __at (0x6f00) uint8_t blink_pair[128];
static uint8_t blink_on=1, backup_active;
static uint8_t color_count;
static unsigned cursor_pos;
static uint8_t cursor_attr,cursor_visible;
static uint8_t *const map=(uint8_t *)0x4000;
#include "atascii.h"
static int previous_key;
static uint16_t repeat_at;

uint16_t ticks(void) {
    volatile uint16_t *f=(volatile uint16_t *)0x5c78;
    return *f;
}
void delay_frames(unsigned n) {
    uint16_t start=ticks();
    while ((uint16_t)(ticks()-start)<n) uart_pump();
}
void hardware_init(void) {
    static const uint16_t prescale[]={243,248,256,260,269,278,286,234};
    uint16_t p=prescale[reg_read(0x11)&7];
    reg_write(0x07,3);
    __asm
    ld iy,0x5c3a
    im 1
    __endasm;
    reg_write(0x68,reg_read(0x68)|0x10);
    reg_write(0x0b,reg_read(0x0b)&0x7f);
    /* A 2 MB Next has 224 usable 8K pages, enough for two 512 KiB rings. */
    if(esx_ide_bank_total(ESX_BANKTYPE_RAM)==224){history_base_page=96;uart_page_mask=63;}
    z80_outp(0x153b,0x10);
    z80_outp(0x143b,p&127);
    z80_outp(0x143b,0x80|(p>>7));
    z80_outp(0x163b,0x18);
    uart_reset_rx();
}
static void ay_write(uint8_t reg,uint8_t value) {
    z80_outp(0xfffd,reg);
    z80_outp(0xbffd,value);
}
void terminal_bell(void) {
    uint8_t mixer;
    z80_outp(0xfffd,0xff); /* AY 1, both stereo outputs. */
    z80_outp(0xfffd,7);
    mixer=z80_inp(0xfffd);
    ay_write(7,(mixer&0xfe)|8); /* Channel A tone on, noise off. */
    ay_write(0,110);
    ay_write(1,0);
    ay_write(11,0);
    ay_write(12,3);
    ay_write(8,0x10); /* Hardware envelope controls amplitude. */
    ay_write(13,0);   /* One descending envelope, then silence. */
}
void uart_put(uint8_t c) NEXT_FASTCALL {
    while(z80_inp(0x133b)&2) uart_pump();
    z80_outp(0x133b,c);
}
void uart_text(const char *s) NEXT_FASTCALL {
    while(*s) uart_put(*s++);
}
/* Page 21 shares MMU3 with the phonebook, font and ESP send buffer.
   Restore the application page before calling network or DOS routines. */
int bank_action(int action) NEXT_FASTCALL {
    uint8_t saved=reg_read(0x53);
    int result;
    reg_write(0x53,21);
    result=bank_dispatch(action);
    reg_write(0x53,saved);
    return result;
}
int key_poll(void) {
    int k; uint16_t now;
    uart_pump(); status_update(); k=bank_action(READ_KEY); now=ticks();
    if(k!=previous_key) { previous_key=k; repeat_at=now+20; return k; }
    if(k && k!=KEY_MENU && k!=KEY_BREAK && (int16_t)(now-repeat_at)>=0) {
        repeat_at=now+3; return k;
    }
    return 0;
}
uint8_t waiting_for_menu_key;
void wait_for_menu_key(void) {
    waiting_for_menu_key=1;
    /* Ignore a held dial/disconnect key and consume the dismissal key's repeats. */
    do { key_poll(); } while(previous_key);
    while(!key_poll()) {}
    do { key_poll(); } while(previous_key);
    waiting_for_menu_key=0;
}
static void map_on(uint8_t p) __z88dk_fastcall __naked {
    p;
    __asm
    di
    ld a,l
    nextreg 0x52,a
    ret
    __endasm;
}
static void map_off(void) __naked {
    __asm
    ld a,(_original_mmu)
    nextreg 0x52,a
    ei
    ret
    __endasm;
}
static void palette(uint8_t i,uint16_t c) {
    reg_write(0x40,i); reg_write(0x44,c>>1); reg_write(0x44,c&1);
}
void video_init(void) {
    uint8_t j;
    original_mmu=reg_read(0x52);
    reg_write(0x69,0); reg_write(0x15,0);
    reg_write(0x68,0x90);
    reg_write(0x14,0xe3); /* Reserve the transparent colour. */
    reg_write(0x43,0x30); reg_write(0x6b,0);
    reg_write(0x6f,0x30); reg_write(0x6e,0x80);
    reg_write(0x1c,8);
    reg_write(0x1b,0);reg_write(0x1b,159);reg_write(0x1b,0);reg_write(0x1b,255);
    reg_write(0x2f,0);reg_write(0x30,0);reg_write(0x31,0);
    /* The complete 512-glyph atlas fits at the end of bank 5.
       Glyphs 256..511 are the underlined versions of all CP437 glyphs. */
    j=reg_read(0x51);
    intrinsic_di();reg_write(0x51,42);
    memcpy((void*)0x7000,font,2048);
    reg_write(0x51,j);intrinsic_ei();
    bank_action(ANSI_FONT);
    color_count=0; page=14;
    video_fill(0,COLS*SCREEN_ROWS,' ',video_attr(0x1ff,0,0));
    /* A blank separator row with the underlined space's single white bottom pixel. */
    video_fill(COLS*ROWS,COLS,' ',1);
    video_page(10);video_fill(0,COLS*SCREEN_ROWS,' ',0);
    video_fill(COLS*ROWS,COLS,' ',1);video_page(14);
    reg_write(0x6b,0xcb);
}
void video_cursor(unsigned pos,uint8_t show) {
    if(cursor_visible) {
        map_on(page);map[cursor_pos*2+1]=cursor_attr;map_off();
        cursor_visible=0;
    }
    if(show && !viewing && pos<COLS*ROWS) {
        map_on(page);cursor_attr=map[pos*2+1];
        map[pos*2+1]=cursor_attr|1;map_off();
        cursor_pos=pos;cursor_visible=1;
    }
}
void video_page(uint8_t p) NEXT_FASTCALL {
    video_cursor(0,0);
    page=viewing&&p==10?15:p;
    if(!viewing)reg_write(0x6e,p==14?0x80:0);
}
/* Bank 7's second 8K page is general RAM, not visible to tilemap hardware.
   Save the alternate page there while the menu uses bank 5. */
void video_backup(uint8_t restore) NEXT_FASTCALL {
    uint8_t mmu1=reg_read(0x51);
    video_cursor(0,0);
    map_on(10);reg_write(0x51,15);
    if(restore)memcpy(map,(void*)0x2000,COLS*SCREEN_ROWS*2);
    else memcpy((void*)0x2000,map,COLS*SCREEN_ROWS*2);
    reg_write(0x51,mmu1);map_off();
    backup_active=!restore;uart_pump();
}
void video_blink(uint8_t on) NEXT_FASTCALL {
    uint8_t i;
    if(on==blink_on)return;
    blink_on=on;
    for(i=0;i<color_count;i++)if(blink_pair[i])
        palette(i*2+1,colors[i][on?0:1]);
}
static unsigned distance(uint16_t a,uint16_t b) {
    int r=(a>>6)-(b>>6),g=((a>>3)&7)-((b>>3)&7),bl=(a&7)-(b&7);
    return r*r+g*g+bl*bl;
}
uint8_t video_attr(uint16_t fg,uint16_t bg,uint8_t underline) {
    uint8_t i,best=0,blink=(underline>>1)&1; unsigned dist,closest=65535;
    underline&=1;
    /* The hardware transparency key cannot be displayed. */
    if((fg>>1)==0xe3) fg^=2;
    if((bg>>1)==0xe3) bg^=2;
    for(i=0;i<color_count;i++) {
        if(colors[i][0]==fg&&colors[i][1]==bg&&blink_pair[i]==blink) return i*2|underline;
    }
    if(color_count<128) {
        i=color_count++; colors[i][0]=fg;colors[i][1]=bg;blink_pair[i]=blink;
        palette(i*2,bg);palette(i*2+1,blink&&!blink_on?bg:fg);return i*2|underline;
    }
    /* Reuse a pair no longer visible on either page before approximating. */
    {
        uint8_t used[128]; unsigned n; memset(used,0,sizeof(used));
        uart_pump();
        video_cursor(0,0);
        map_on(14);for(n=1;n<COLS*SCREEN_ROWS*2;n+=2) used[map[n]>>1]=1;map_off();uart_pump();
        if(backup_active){map_on(15);for(n=1;n<COLS*SCREEN_ROWS*2;n+=2) used[map[n]>>1]=1;map_off();uart_pump();}
        map_on(10);for(n=1;n<COLS*SCREEN_ROWS*2;n+=2) used[map[n]>>1]=1;map_off();uart_pump();
        for(i=0;i<128;i++) {
            if(!used[i]) { colors[i][0]=fg;colors[i][1]=bg;blink_pair[i]=blink;palette(i*2,bg);palette(i*2+1,blink&&!blink_on?bg:fg);return i*2|underline; }
            dist=distance(fg,colors[i][0])+distance(bg,colors[i][1])+(blink!=blink_pair[i]?150:0);
            if(dist<closest){closest=dist;best=i;}
        }
    }
    return best*2|underline;
}
void video_cell(unsigned pos,uint8_t ch,uint8_t attr) {
    map_on(page);map[pos*2]=ch;map[pos*2+1]=attr;map_off();
}
void video_fill(unsigned pos,unsigned count,uint8_t ch,uint8_t attr) {
    uint8_t *p=map+pos*2;
    if(!count)return;
    uart_pump();
    map_on(page);
    p[0]=ch;p[1]=attr;
    video_repeat_pair(p,(count-1)*2);
    map_off();
    uart_pump();
}
void video_move(unsigned dst,unsigned src,unsigned count) {
    uart_pump();
    map_on(page);memmove(map+dst*2,map+src*2,count*2);map_off();
    uart_pump();
}


void video_view_begin(void) {
    video_backup(0);
    viewing=1;
    if(page==10)page=15;
    reg_write(0x6e,0);
}
void video_view_end(void) {
    viewing=0;
    video_backup(1);
    video_page(page==15?10:14);
}
static void video_line(uint8_t p,uint8_t row,const char *text,uint8_t a) {
    uint8_t *dst=map+(unsigned)row*COLS*2;
    uint8_t i;
    uart_pump();map_on(p);
    for(i=0;i<COLS;i++){
        *dst++=*text?*text++:' ';
        *dst++=a;
    }
    map_off();uart_pump();
}
void video_view_line(uint8_t row,const char *text){
    video_line(10,row,text,video_attr(0x16d,0,0));
}
void video_status_line(const char *text) NEXT_FASTCALL{
    uint8_t a=video_attr(0,0x1ff,0);
    video_line(14,SCREEN_ROWS-1,text,a);
    video_line(10,SCREEN_ROWS-1,text,a);
    if(backup_active)video_line(15,SCREEN_ROWS-1,text,a);
}
