#include "atascii.h"
#pragma codeseg PAGE_21
#pragma constseg PAGE_21

/* Draw directly into the main tilemap, leaving the terminal parser and
   scrollback untouched. Positions are zero-based, in 80-column cells. */
#define AT(row,col) ((row)*COLS+(col))
static void label(unsigned pos,uint8_t attr,const char *s){
    while(*s)video_cell(pos++,*s++,attr);
}
static void rule(unsigned pos,unsigned width,uint8_t attr,const char *heading){
    video_fill(pos,width,196,attr);
    label(pos+2,attr,heading);
}

static void monitor(void){
    static const uint16_t stripe[]={0x1c9,0x1f8,0x078,0x03f};
    uint8_t rim=bank_color(0x0ef,0),shade=bank_color(0x05c,0);
    uint8_t screen=bank_color(0x0fa,0x00a),i;
    unsigned p=AT(4,48);
    /* CRT bezel, screen and stand. */
    video_fill(p,23,220,rim);
    for(i=1;i<=8;i++){
        p+=COLS;
        video_cell(p,219,rim);
        video_fill(p+1,21,' ',screen);
        video_cell(p+22,219,rim);
    }
    video_fill(AT(13,48),23,219,rim);
    /* Continue the right shadow past the lower bezel to the bottom shadow. */
    for(i=5;i<=13;i++)video_cell(AT(i,71),219,shade);
    video_fill(AT(14,49),23,223,shade);
    video_fill(AT(14,56),7,219,shade);
    video_fill(AT(15,52),15,223,rim);
    video_cell(AT(13,68),254,bank_color(0x042,0x0ef));
    /* Block prompt and four diagonal Spectrum stripes. */
    for(i=0;i<5;i++){
        uint8_t dx=i<3?i:4-i;
        video_fill(AT(6+i,51+dx),2,219,screen);
    }
    video_fill(AT(10,55),5,220,screen);
    for(i=0;i<4;i++){
        uint8_t a=bank_color(stripe[i],0x00a),j;
        for(j=0;j<3;j++)video_fill(AT(10+j,62+i*2-j),2,219,a);
    }
}

void draw_main_menu(void){
    static const char *const items[]={
        "Connect to host","Dialing directory","Direct ESP / AT terminal","Encoding","Bell",
        "View text buffer","Save text buffer","Clear text buffer","Configure Wi-Fi"
    };
    static const char *const keys[]={
        "EDIT","TRUE VIDEO / INV VIDEO","CAPS SHIFT + UP / DOWN","DELETE","EXTEND or CAPS SHIFT + 9",
        "CAPS + SYMBOL + letter","BREAK"
    };
    static const char *const actions[]={
        "Open online menu","History page up / down","ANSI BBS Page Up / Down",
        "Backspace","Send ESC","Send Ctrl + letter","Send Ctrl-C / cancel"
    };
    static const uint8_t rows[]={5,6,7,8,9,13,14,15,28};
    static const char hotkeys[]="CPATBHSXW";
    uint8_t i,a,cyan=bank_color(0x03f,0),white=bank_color(0x1ff,0);
    uint8_t gold=bank_color(0x1f9,0),bar=bank_color(BAR_INK,BAR_PAPER);
    uint8_t key=bank_color(0,0x03f),buffer=bank_color(0,0x0f4);
    video_fill(0,COLS,' ',bar);
    label(0,bar,"NextTerm v1.01");
    label(COLS-10,bar,"kiFla 2026");
    rule(AT(3,3),34,cyan," TERMINAL ");
    rule(AT(11,3),34,bank_color(0x0f4,0)," TEXT BUFFER ");
    for(i=0;i<sizeof(rows);i++){
        unsigned pos=AT(rows[i],4);
        a=i<5?key:i<8?buffer:bank_color(0,0x1f9);
        video_fill(pos,3,' ',a);
        video_cell(pos+1,hotkeys[i],a);
        label(pos+5,white,items[i]);
    }
    label(AT(8,20),gold,encoding_mode==PETSCII_MODE?"PETSCII 40x25":
          encoding_mode==ATASCII_MODE?"ATASCII 40x24":"ANSI / CP437");
    label(AT(9,20),gold,bell_enabled?"ON":"OFF");
    monitor();
    rule(AT(17,3),74,cyan," KEYBOARD SHORTCUTS ");
    for(i=0;i<7;i++){
        unsigned pos=AT(19+i,3);
        uint16_t bg=i&1?0x001:0x00a;
        a=bank_color(0x1ff,bg);
        video_fill(pos,74,' ',a);
        label(pos+4,bank_color(0x0ef,bg),keys[i]);
        label(pos+38,a,actions[i]);
    }
    video_fill(AT(26,3),74,196,cyan);
}
