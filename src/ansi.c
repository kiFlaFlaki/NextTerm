#include "platform.h"
#include "ansi.h"
#include "network.h"
#include "history.h"
#include "format.h"
#include <string.h>
#define BOLD 1
#define DIM 2
#define UNDER 4
#define REVERSE 8
#define HIDE 16
#define BLINK 32
static const uint16_t ansi16[16]={0,0x140,0x028,0x168,0x005,0x145,0x02d,0x16d,
    0x092,0x1d2,0x0ba,0x1fa,0x097,0x1d7,0x0bf,0x1ff};
typedef struct {uint8_t x,y,flags,g0,g1,shift,origin,wrap,insert,app,visible,pending;uint16_t fg,bg;} State;
static volatile State t;
#ifdef __SDCC
/* Spare ULA storage, beyond the tilemap and the saved menu state. */
static __at (0x59c0) State saved;
static __at (0x59d0) State primary;
#else
static State saved,primary;
#endif
static uint8_t primary_top,primary_bottom;
static uint8_t top,bottom,mode,priv,inter,argc_,attr,attr_dirty,alt;
#ifdef __SDCC
static __at (0x57a1) uint16_t args[16];
static __at (0x5751) uint8_t tabs[COLS];
#else
static uint16_t args[16];
static uint8_t tabs[COLS];
#endif
static uint8_t menu_active,capture;
static
#ifdef __SDCC
__at (0x5914)
#endif
struct {State t,saved,primary;uint8_t top,bottom,mode,priv,inter,argc_,alt,tabs[COLS];uint16_t args[16];} menu_save;
#ifdef __SDCC
static __at (0x57c1) char reply[32];
#else
static char reply[32];
#endif
static unsigned pos(void){return (unsigned)t.y*COLS+t.x;}
static uint8_t limit(int n,int max){if(n<0)return 0;if(n>max)return max;return n;}
static unsigned arg(unsigned i,unsigned def){return i<argc_&&args[i]?args[i]:def;}
static uint16_t color(unsigned n) {
    unsigned r,g,b;
    if(n<16)return ansi16[n];
    if(n>=232){r=(n>255?23:n-232)*7/23;return r*73;}
    n-=16;r=n/36;g=(n/6)%6;b=n%6;
    return (r*7/5)*64+(g*7/5)*8+b*7/5;
}
static uint8_t rendition(void) {
    uint16_t f=t.fg,b=t.bg,tmp;uint8_t i;
    if(!attr_dirty)return attr;
    if(t.flags&BOLD)for(i=0;i<8;i++)if(f==ansi16[i]){f=ansi16[i+8];break;}
    if(t.flags&DIM)f=((f>>1)&0xdb);
    if(t.flags&REVERSE){tmp=f;f=b;b=tmp;}
    if(t.flags&HIDE)f=b;
    attr=video_attr(f,b,((t.flags&UNDER)!=0)|((t.flags&BLINK)?2:0));attr_dirty=0;
    return attr;
}
static void erase(unsigned p,unsigned n){video_fill(p,n,' ',rendition()&254);}
void ansi_cursor(uint8_t visible) NEXT_FASTCALL {video_cursor(pos(),visible&&t.visible);}
static void scroll_up(unsigned a,unsigned b,unsigned n){
    unsigned p=a*COLS,rows=b-a+1;if(n>rows)n=rows;
    if(n<rows)video_move(p,p+n*COLS,(rows-n)*COLS);
    erase(p+(rows-n)*COLS,n*COLS);
}
static void scroll_down(unsigned a,unsigned b,unsigned n){
    unsigned p=a*COLS,rows=b-a+1;if(n>rows)n=rows;
    if(n<rows)video_move(p+n*COLS,p,(rows-n)*COLS);
    erase(p,n*COLS);
}
static void index_(void){t.pending=0;if(t.y==bottom)scroll_up(top,bottom,1);else if(t.y<ROWS-1)t.y++;}
static void reverse_index(void){t.pending=0;if(t.y==top)scroll_down(top,bottom,1);else if(t.y)t.y--;}
static void home(void){t.x=0;t.y=t.origin?top:0;t.pending=0;}
static void defaults(void){
    memset((void*)&t,0,sizeof(t));t.fg=ansi16[7];t.bg=0;t.wrap=1;t.visible=1;
    top=0;bottom=ROWS-1;attr_dirty=1;
}
void ansi_reset(void){
    unsigned i;video_cursor(0,0);video_page(menu_active?10:14);alt=0;mode=0;
    defaults();saved=t;primary=t;for(i=0;i<COLS;i++)tabs[i]=(i%8==0);
    erase(0,COLS*ROWS);
}
void ansi_menu_enter(void){
    menu_save.t=t;menu_save.saved=saved;menu_save.primary=primary;
    menu_save.top=top;menu_save.bottom=bottom;menu_save.mode=mode;menu_save.priv=priv;
    menu_save.inter=inter;menu_save.argc_=argc_;menu_save.alt=alt;
    memcpy(menu_save.tabs,tabs,sizeof(tabs));memcpy(menu_save.args,args,sizeof(args));
    video_backup(0);menu_active=1;ansi_reset();
}
void ansi_menu_exit(void){
    menu_active=0;video_backup(1);video_page(menu_save.alt?10:14);
    t=menu_save.t;saved=menu_save.saved;primary=menu_save.primary;
    top=menu_save.top;bottom=menu_save.bottom;mode=menu_save.mode;priv=menu_save.priv;
    inter=menu_save.inter;argc_=menu_save.argc_;alt=menu_save.alt;attr_dirty=1;
    memcpy(tabs,menu_save.tabs,sizeof(tabs));memcpy(args,menu_save.args,sizeof(args));
}
void ansi_clear(void){video_cursor(0,0);home();erase(0,COLS*ROWS);}
static void sgr(void) {
    unsigned i,n;uint16_t c;
    for(i=0;i<argc_;i++){
        n=args[i];
        switch(n){
        case 0:t.flags=0;t.fg=ansi16[7];t.bg=0;break;
        case 1:t.flags|=BOLD;break;case 2:t.flags|=DIM;break;
        case 4:case 21:t.flags|=UNDER;break;
        case 5:case 6:t.flags|=BLINK;break;
        case 7:t.flags|=REVERSE;break;case 8:t.flags|=HIDE;break;
        case 22:t.flags&=~(BOLD|DIM);break;case 24:t.flags&=~UNDER;break;
        case 25:t.flags&=~BLINK;break;case 27:t.flags&=~REVERSE;break;case 28:t.flags&=~HIDE;break;
        case 39:t.fg=ansi16[7];break;case 49:t.bg=0;break;
        case 38:case 48:
            if(i+2<argc_&&args[i+1]==5){c=color(args[i+2]);i+=2;}
            else if(i+4<argc_&&args[i+1]==2){
                c=(limit(args[i+2],255)>>5)*64+(limit(args[i+3],255)>>5)*8+(limit(args[i+4],255)>>5);i+=4;
            }else break;
            if(n==38)t.fg=c;else t.bg=c;break;
        default:
            if(n>=30&&n<=37)t.fg=ansi16[n-30];
            if(n>=40&&n<=47)t.bg=ansi16[n-40];
            if(n>=90&&n<=97)t.fg=ansi16[n-82];
            if(n>=100&&n<=107)t.bg=ansi16[n-92];
        }
    }
    attr_dirty=1;
}
static void set_mode(uint8_t on){
    unsigned i;
    for(i=0;i<argc_;i++){
        if(!priv){if(args[i]==4)t.insert=on;continue;}
        switch(args[i]){
        case 1:t.app=on;break;case 6:t.origin=on;home();break;case 7:t.wrap=on;break;
        case 25:t.visible=on;break;
        case 47:case 1047:case 1049:
            if(on&&!alt){primary=t;primary_top=top;primary_bottom=bottom;video_page(10);alt=1;defaults();erase(0,COLS*ROWS);}
            if(!on&&alt){video_page(14);alt=0;t=primary;attr_dirty=1;top=primary_top;bottom=primary_bottom;}
            break;
        case 1048:if(on)saved=t;else{t=saved;attr_dirty=1;}break;
        }
    }
}
static void csi(uint8_t c){
    unsigned n=arg(0,1),p=pos(),i,lo=t.origin?top:0,hi=t.origin?bottom:ROWS-1;
    if(n>COLS*ROWS)n=COLS*ROWS;
    switch(c){
    case 'A':t.y=limit((int)t.y-n,hi);if(t.y<lo)t.y=lo;break;
    case 'B':case 'e':t.y=limit(t.y+n,hi);break;
    case 'C':case 'a':t.x=limit(t.x+n,COLS-1);break;
    case 'D':t.x=limit((int)t.x-n,COLS-1);break;
    case 'E':t.y=limit(t.y+n,hi);t.x=0;break;
    case 'F':t.y=limit((int)t.y-n,hi);if(t.y<lo)t.y=lo;t.x=0;break;
    case 'G':case 96:t.x=limit(n-1,COLS-1);break;
    case 'd':t.y=limit(lo+n-1,hi);break;
    case 'H':case 'f':t.y=limit(lo+n-1,hi);t.x=limit(arg(1,1)-1,COLS-1);break;
    case 'J':if(args[0]==0)erase(p,COLS*ROWS-p);else if(args[0]==1)erase(0,p+1);else if(args[0]==2||args[0]==3)ansi_clear();break;
    case 'K':if(args[0]==0)erase(p,COLS-t.x);else if(args[0]==1)erase(p-t.x,t.x+1);else if(args[0]==2)erase(p-t.x,COLS);break;
    case 'X':if(n>COLS-t.x)n=COLS-t.x;erase(p,n);break;
    case '@':if(n>COLS-t.x)n=COLS-t.x;video_move(p+n,p,COLS-t.x-n);erase(p,n);break;
    case 'P':if(n>COLS-t.x)n=COLS-t.x;video_move(p,p+n,COLS-t.x-n);erase(p+COLS-t.x-n,n);break;
    case 'L':if(t.y>=top&&t.y<=bottom)scroll_down(t.y,bottom,n);break;
    case 'M':if(t.y>=top&&t.y<=bottom)scroll_up(t.y,bottom,n);break;
    case 'S':scroll_up(top,bottom,n);break;case 'T':scroll_down(top,bottom,n);break;
    case 'r':if(n<arg(1,ROWS)&&arg(1,ROWS)<=ROWS){top=n-1;bottom=arg(1,ROWS)-1;home();}break;
    case 'm':sgr();return;
    case 's':saved=t;return;case 'u':t=saved;attr_dirty=1;return;
    case 'h':set_mode(1);return;case 'l':set_mode(0);return;
    case 'g':if(args[0]==0)tabs[t.x]=0;else if(args[0]==3)memset(tabs,0,sizeof(tabs));break;
    case 'I':while(n--){do{if(t.x==COLS-1)break;t.x++;}while(!tabs[t.x]);}break;
    case 'Z':while(n--){do{if(!t.x)break;t.x--;}while(!tabs[t.x]);}break;
    case 'n':
        if(args[0]==5)net_text("\033[0n");
        if(args[0]==6){char *p=format_number(format_text(reply,"\033["),t.y+1,0);*p++=';';p=format_number(p,t.x+1,0);*p++='R';*p=0;net_text(reply);}return;
    case 'c':net_text(priv=='>'?"\033[>0;1;0c":"\033[?1;2c");return;
    case 'b':for(i=0;i<n;i++)ansi_feed(inter);return;
    default:return;
    }
    t.pending=0;
}
static uint8_t dec_graph(uint8_t c){
    static const uint8_t glyphs[]={4,177,9,12,13,10,248,241,10,11,217,191,218,192,197,196,196,196,196,196,195,180,193,194,179,243,242,227,216,156,250};
    if(c>=96&&c<=126)return glyphs[c-96];return c;
}
void ansi_feed(uint8_t c) NEXT_FASTCALL {
    static uint8_t last_print,osc_esc;
    unsigned p;
    if(c==7&&mode!=4){terminal_bell();return;}
    video_cursor(0,0);
    if(c==0x18||c==0x1a){mode=0;return;}
    if(mode==4){if(c==7||(osc_esc&&c==92)){mode=0;osc_esc=0;}else osc_esc=(c==27);return;}
    if(c==27){mode=1;return;}
    if(mode==2){
        if(c>='0'&&c<='9'){if(args[argc_-1]<1000)args[argc_-1]=args[argc_-1]*10+c-'0';return;}
        if(c==';'||c==':'){if(argc_<16)args[argc_++]=0;return;}
        if(c=='?'||c=='>'){priv=c;return;}
        if(c>=32&&c<=47)return;
        if(c>=64&&c<=126){mode=0;inter=last_print;csi(c);}return;
    }
    if(mode==3){if(priv=='(')t.g0=c=='0';else t.g1=c=='0';mode=0;return;}
    if(mode==1){
        mode=0;
        switch(c){
        case '[':mode=2;priv=0;argc_=1;args[0]=0;return;
        case ']':case 'P':case '^':case '_':mode=4;osc_esc=0;return;
        case '(':case ')':priv=c;mode=3;return;
        case '7':saved=t;return;case '8':t=saved;attr_dirty=1;return;
        case 'D':index_();return;case 'E':t.x=0;index_();return;
        case 'M':reverse_index();return;case 'H':tabs[t.x]=1;return;
        case 'c':ansi_reset();return;
        }
        return;
    }
    if(capture&&c<32)history_char(c);
    switch(c){
    case 0:case 127:return;
    case 8:if(t.x)t.x--;t.pending=0;return;
    case 9:do{if(t.x==COLS-1)break;t.x++;}while(!tabs[t.x]);t.pending=0;return;
    case 10:case 11:index_();return;
    case 12:ansi_clear();return;
    case 13:t.x=0;t.pending=0;return;
    case 14:t.shift=1;return;case 15:t.shift=0;return;
    }
    if(c<32)return;
    last_print=c;
    if(t.pending){t.x=0;index_();}
    if(t.shift?t.g1:t.g0)c=dec_graph(c);
    if(capture)history_char(c);
    p=pos();if(t.insert&&t.x<COLS-1)video_move(p+1,p,COLS-t.x-1);
    video_cell(p,c,rendition());
    if(t.x<COLS-1)t.x++;else if(t.wrap)t.pending=1;
}
void ansi_receive(uint8_t c) NEXT_FASTCALL {capture=1;ansi_feed(c);capture=0;}
void ansi_text(const char *s) NEXT_FASTCALL {while(*s)ansi_feed(*s++);}
void ansi_key(int k) NEXT_FASTCALL {
    if(k>=KEY_UP&&k<=KEY_RIGHT){
        static const char arrows[]="ABDC";net_put(27);net_put(t.app?'O':'[');net_put(arrows[k-KEY_UP]);
    }else if(k==KEY_DELETE)net_text("\033[3~");
    else if(k==KEY_HOME)net_text("\033[H");
    else if(k==KEY_BBS_PAGE_UP)net_text("\033[5~");
    else if(k==KEY_BBS_PAGE_DOWN)net_text("\033[6~");
    else if(k==KEY_END)net_text("\033[F");
    else if(k>0&&k<256)net_put(k);
}
