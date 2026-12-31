#include "atascii.h"
#include "history.h"
#include <intrinsic.h>
#include <z80.h>
#include <string.h>
#pragma codeseg PAGE_21
#pragma constseg PAGE_21
static uint8_t last_key,caps_lock,inverse_key;
static void ay_write(uint8_t reg,uint8_t value) {
    z80_outp(0xfffd,reg);
    z80_outp(0xbffd,value);
}
static void play_bell(void) {
    uint8_t mixer;
    if(!bell_enabled)return;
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
static uint8_t wide_keys,pet,lower;

/* The dedicated Next keys are read separately from the 8x5 matrix. */
static int raw_key(void) {
    static const uint8_t normal[]=" zxcvasdfgqwert1234509876poiuy\rlkjh  mnb";
    static const uint8_t symbol[40]={
        0,':',96,'?','/','~','|',92,'{','}', 0,0,0,'<','>',
        '!','@','#','$','%','_',')','(',39,'&',
        '"',';',0,']','[', 13,'=','+','-','^',' ',0,'.',',','*'};
    uint8_t ext=reg_read(0xb0), e=reg_read(0xb1), bits[8], i,j;
    uint8_t cs,ss,c;
    static uint8_t page_arrow,page_digit;
    if(e&0x40) return KEY_MENU;
    if(e&0x20) return KEY_BREAK;
    if(e&0x08) return KEY_PAGE_UP;
    if(e&0x10) return KEY_PAGE_DOWN;
    if(e&0x80) return 8;
    if(e&1) return 27;
    if(e&0x02) { if(!last_key) caps_lock^=1; last_key=1; return 0; }
    last_key=0;
    if(ext&0x80) return ';';
    if(ext&0x40) return '"';
    if(ext&0x20) return ',';
    if(ext&0x10) return '.';
    /* Keep a shifted key shifted until release, even if CAPS comes up first. */
    page_arrow&=ext;
    if(ext&12){
        uint8_t arrow=ext&8?8:4;
        if(!(z80_inp(0xfefe)&1))page_arrow=arrow;
        if(page_arrow==arrow)return arrow==8?KEY_BBS_PAGE_UP:KEY_BBS_PAGE_DOWN;
        return arrow==8?KEY_UP:KEY_DOWN;
    }
    if(ext&2) return KEY_LEFT;
    if(ext&1) return KEY_RIGHT;
    for(i=0;i<8;i++) bits[i]=(uint8_t)(~z80_inp(((uint16_t)(255^(1u<<i))<<8)|0xfe))&31;
    cs=bits[0]&1; ss=bits[7]&2;
    page_digit&=bits[3];
    if(cs&&!ss)page_digit=bits[3]&12;
    if(page_digit)return page_digit&4?KEY_BBS_PAGE_UP:KEY_BBS_PAGE_DOWN;
    bits[0]&=30; bits[7]&=29;
    for(i=0;i<8;i++) for(j=0;j<5;j++) if(bits[i]&(1<<j)) {
        c=normal[i*5+j];
        if(cs&&ss&&wide_keys){
            if(pet&&c>='0'&&c<='9')return 350+c-'0';
            if(pet&&c==32)return 340;
            /* Distinguish Ctrl-H/I/M graphics from DELETE, TAB and ENTER. */
            if(c>='a'&&c<='z')return 300+c-'a'+1;
            if(c=='0')return 300;
            if(c=='9')return 330;
            if(c=='8')return 331;
            if(c=='7')return 332;
            if(c=='6')return 333;
            if(c=='5')return 334;
        }
        if(cs&&ss&&c>='a'&&c<='z') return c-'a'+1;
        if(cs) {
            switch(c) {
                case '0':return 8; case '1':return KEY_MENU; case '5':return KEY_LEFT;
                case '6':return KEY_DOWN; case '7':return KEY_UP; case '8':return KEY_RIGHT;
                case '9':return 27; /* ESC shortcut: CAPS SHIFT + 9. */
                case ' ':return KEY_BREAK;
            }
        }
        if(ss) return symbol[i*5+j];
        if(c>='a'&&c<='z'&&(cs!=caps_lock)) c-=32;
        return c;
    }
    return 0;
}

/* Original bitmaps for codes 0..31, 96 and 123..127. */
static const uint8_t graphics[][8]={
    {0,102,255,255,126,60,24,0}, {24,24,24,31,31,24,24,24},
    {3,3,3,3,3,3,3,3}, {24,24,24,248,248,0,0,0},
    {24,24,24,248,248,24,24,24}, {0,0,0,248,248,24,24,24},
    {1,2,4,8,16,32,64,128}, {128,64,32,16,8,4,2,1},
    {1,3,7,15,31,63,127,255}, {0,0,0,0,15,15,15,15},
    {128,192,224,240,248,252,254,255}, {15,15,15,15,0,0,0,0},
    {240,240,240,240,0,0,0,0}, {255,255,0,0,0,0,0,0},
    {0,0,0,0,0,0,255,255}, {0,0,0,0,240,240,240,240},
    {24,60,24,102,255,102,24,60}, {0,0,0,31,31,24,24,24},
    {0,0,0,255,255,0,0,0}, {24,24,24,255,255,24,24,24},
    {0,0,60,60,60,60,0,0}, {0,0,0,0,255,255,255,255},
    {192,192,192,192,192,192,192,192}, {0,0,0,255,255,24,24,24},
    {24,24,24,255,255,0,0,0}, {240,240,240,240,240,240,240,240},
    {24,24,24,31,31,0,0,0}, {255,129,189,161,185,161,189,255},
    {24,60,126,24,24,24,24,0}, {24,24,24,24,126,60,24,0},
    {0,16,48,127,127,48,16,0}, {0,8,12,254,254,12,8,0},
    {0,24,60,126,126,60,24,0}, {24,60,126,255,126,24,60,0},
    {24,24,24,24,24,24,24,24}, {240,192,224,176,24,24,24,24},
    {2,6,14,30,62,30,14,6}, {64,96,112,120,124,120,112,96}
};
static const uint8_t wide[]={0,3,12,15,48,51,60,63,192,195,204,207,240,243,252,255};
static uint8_t x,y,quoted,cursor,tabs[40];
uint8_t at_normal,at_inverse;
enum {
    FIELD_TOP=((ROWS-24)/2)*COLS,
    FIELD_LAST=FIELD_TOP+23*COLS
};
static void clear_field(void){
    x=y=0;
    video_fill(FIELD_TOP,24*COLS,' ',at_normal);
}

/* MMU2 temporarily exposes bank 5's glyphs. Leave the underlined space
   intact for the status bar's top edge. A space uses the ordinary blank tile. */
#include "petscii_font.h"
static void font_setup(uint8_t wide_mode){
    uint8_t saved=reg_read(0x52),row,bits;
    unsigned c;
    for(c=0;c<(wide_mode?128:256);c++){
        uint8_t *base=(uint8_t*)0x5000+c*8;
        uint8_t *dest=base+2048;
        const uint8_t *src=base;
        if(wide_mode){
            if(c==32)continue;
            if(pet){
                src=pet_bitmap(pet_glyph(c,lower));
            }else if(c<32)src=graphics[c];
            else if(c==96)src=graphics[32];
            else if(c>=123)src=graphics[c-90];
        }
        intrinsic_di();reg_write(0x52,11);
        for(row=0;row<8;row++){
            bits=src[row];
            if(wide_mode){
                dest[row]=wide[bits>>4];
                dest[1024+row]=wide[bits&15];
            }else dest[row]=row==7?255:bits;
        }
        reg_write(0x52,saved);intrinsic_ei();
        uart_pump();
    }
}

static unsigned position(void){return FIELD_TOP+y*COLS+x*2;}
static void show_cursor(uint8_t on){
    uint8_t saved,mask;
    uint8_t *attr;
    if(cursor==on)return;
    saved=reg_read(0x52);
    attr=(uint8_t*)0x4001+position()*2;
    mask=at_inverse^at_normal;
    intrinsic_di();reg_write(0x52,14);
    attr[0]^=mask;attr[2]^=mask;
    reg_write(0x52,saved);intrinsic_ei();
    cursor=on;
}
static void advance_line(void){
    x=0;
    if(y<23)y++;
    else{
        video_move(FIELD_TOP,FIELD_TOP+COLS,23*COLS);
        video_fill(FIELD_LAST,80,' ',at_normal);
    }
}
/* Closest CP437 symbols for the text-only history and TXT export. */
static const uint8_t text_symbols[]={
    42,195,222,217,180,191,'/','\\',220,220,220,223,223,223,220,220,
    42,218,196,197,249,220,221,194,193,221,192,'E','^','v','<','>'
};
static void receive(uint8_t c){
    unsigned p=position(),remaining=78-2*x;
    uint8_t code=c&127,a=c&128?at_inverse:at_normal;
    show_cursor(0);
    if(c==155){quoted=0;advance_line();history_char(10);return;}
    if(!quoted)switch(c){
    case 27:quoted=1;return;
    case 28:y=y?y-1:23;return;
    case 29:y=y==23?0:y+1;return;
    case 30:x=x?x-1:39;return;
    case 31:x=x==39?0:x+1;return;
    case 125:clear_field();history_char(12);return;
    case 126:
        if(x)x--;else if(y){y--;x=39;}else return;
        video_fill(position(),2,' ',at_normal);history_char(8);return;
    case 127:
        do{if(++x==40){advance_line();break;}}while(!tabs[x]);
        history_char(9);return;
    case 156:case 157:
        x=0;p=position();
        if(y<23){
            if(c==156)video_move(p,p+80,FIELD_LAST-p);
            else video_move(p+80,p,FIELD_LAST-p);
        }
        video_fill(c==156?FIELD_LAST:p,80,' ',at_normal);return;
    case 158:case 159:tabs[x]=c==159;return;
    case 253:play_bell();return;
    case 254:case 255:
        if(remaining){
            if(c==254)video_move(p,p+2,remaining);
            else video_move(p+2,p,remaining);
        }
        video_fill(c==254?p+remaining:p,2,' ',at_normal);return;
    }
    quoted=0;
    if(code==32)video_fill(p,2,32,a);
    else{
        video_cell(p,code,a|1);
        video_cell(p+1,code+128,a|1);
    }
    if(code<32)code=text_symbols[code];
    else if(code==96||code==123)code='*';
    else if(code==125)code='^';
    else if(code==126)code='<';
    else if(code==127)code='>';
    history_char(code);
    if(++x==40)advance_line();
}

#include "petscii.h"
int bank_dispatch(int action) NEXT_FASTCALL {
    static const uint8_t arrows[]={28,29,30,31};
    uint8_t i;
    if(action==READ_KEY)return raw_key();
    if(action==MAIN_MENU){draw_main_menu();return 0;}
    if(action==BELL){play_bell();return 0;}
    if(action>=ANSI_FONT&&action<=PET_FONT){
        wide_keys=action!=ANSI_FONT;pet=action==PET_FONT;lower=0;
        inverse_key=0;
        x=y=quoted=cursor=0;
        for(i=0;i<40;i++)tabs[i]=(i%8)==0;
        font_setup(wide_keys);
        if(pet){pet_init();return 0;}
        if(wide_keys)clear_field();
    }else if(action==SUSPEND_KEYS)wide_keys=0;
    else if(action==RESUME_KEYS)wide_keys=1;
    else if(action==CURSOR_ON||action==CURSOR_OFF){
        if(pet)pet_cursor(action==CURSOR_ON);else show_cursor(action==CURSOR_ON);
    }
    else if(action>=AT_KEY){
        action-=AT_KEY;
        if(pet)return pet_key(action);
        if(action>=KEY_UP&&action<=KEY_RIGHT)return arrows[action-KEY_UP];
        if(action==13)return 155;
        if(action==8)return 126;
        if(action==9)return 127;
        if(action==330){inverse_key^=128;return 256;}
        if(action==331)return 125;
        if(action==332)return 255;
        if(action==333)return 254;
        if(action==334)return 127;
        if(action>=300&&action<=326)return (action-300)|inverse_key;
        if(action>=32&&action<125)return action|inverse_key;
        return action;
    }else if(pet)pet_receive(action);
    else receive(action);
    return 0;
}
