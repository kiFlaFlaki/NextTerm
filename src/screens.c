#include "screens.h"
#include "format.h"
#include <string.h>
#pragma codeseg PAGE_20
#pragma constseg PAGE_20

/* PAGE_20 leaves the directory and palette in MMU3 accessible. */
#define AT(row,col) ((row)*COLS+(col))
static void text_at(unsigned pos,uint8_t attr,const char *s){
    while(*s)video_cell(pos++,*s++,attr);
}
static void field(unsigned pos,uint8_t attr,const char *s,uint8_t width){
    while(width&&*s){
        video_cell(pos++,width==1&&s[1]?'~':*s,attr);
        s++;width--;
    }
}
static void action(uint8_t col,char key,const char *label,uint16_t color){
    unsigned p=AT(28,col);
    uint8_t a=video_attr(0,color,0);
    video_fill(p,3,' ',a);video_cell(p+1,key,a);
    text_at(p+4,video_attr(0x1ff,0,0),label);
}
static uint8_t header(const char *title){
    uint8_t bar=video_attr(BAR_INK,BAR_PAPER,0);
    video_fill(0,COLS,' ',bar);
    text_at(0,bar,"NextTerm v1.00");
    text_at((COLS-strlen(title))/2,bar,title);
    return bar;
}
void draw_directory(uint8_t view,const Entry *entries,uint8_t count){
    static const char *const titles[]={
        "DIALING DIRECTORY","ADD ENTRY","EDIT ENTRY","DELETE ENTRY","CONNECT"
    };
    uint8_t bar=header(titles[view]),cyan=video_attr(0x03f,0,0);
    uint8_t gold=video_attr(0x1f9,0,0),i;
    char digits[12];
    format_text(format_number(digits,count,0)," / 24");
    text_at(count<10?74:73,bar,digits);
    if(view!=BOOK_LIST){
        video_fill(AT(2,2),76,196,cyan);
        if(view!=BOOK_ADD){
            text_at(AT(4,4),gold,entries->name);
            text_at(AT(5,4),cyan,entries->host);
        }
        if(view==BOOK_CONNECT)return;
        if(view==BOOK_ADD||view==BOOK_EDIT){
            uint8_t blue_hint=video_attr(0x0ef,0,0);
            text_at(AT(8,4),cyan,"Name");
            text_at(AT(11,4),cyan,"Host / IP");
            text_at(AT(14,4),cyan,"Port");
            text_at(AT(14,24),blue_hint,"Default 23");
            text_at(AT(17,4),cyan,"Mode");
            text_at(AT(17,24),blue_hint,"T  Telnet (default)    R  Raw");
        }
        text_at(AT(26,4),cyan,"ENTER  Confirm");
        text_at(AT(26,29),cyan,"BREAK  Cancel");
        video_fill(AT(28,2),76,196,cyan);
        return;
    }
    text_at(AT(2,4),cyan,"#");
    text_at(AT(2,7),cyan,"NAME");
    text_at(AT(2,33),cyan,"HOST / IP");
    text_at(AT(2,65),cyan,"PORT");
    text_at(AT(2,71),cyan,"MODE");
    for(i=0;i<count;i++){
        const Entry *entry=entries+i;
        unsigned p=AT(i+3,0);
        uint16_t bg=i&1?0x00a:0x001;
        uint8_t white=video_attr(0x1ff,bg,0),blue=video_attr(0x0ef,bg,0);
        video_fill(p+2,76,' ',white);
        format_number(digits,i+1,0);
        text_at(p+(i<9?4:3),video_attr(0x03f,bg,0),digits);
        field(p+7,white,entry->name,24);
        field(p+33,blue,entry->host,29);
        format_number(digits,entry->port,0);
        text_at(p+69-strlen(digits),white,digits);
        text_at(p+71,video_attr(entry->telnet?0x0f4:0x1f9,bg,0),entry->telnet?"Telnet":"Raw");
    }
    if(!count){
        text_at(AT(12,30),cyan,"No saved connections");
        text_at(AT(14,24),gold,"Press A to add your first entry.");
    }
    video_fill(AT(27,2),76,196,cyan);
    action(2,'C',"Connect",0x03f);
    action(16,'A',"Add",0x0f4);
    action(26,'E',"Edit",0x1f9);
    action(37,'D',"Delete",0x19b);
    action(50,'B',"Back",0x03f);
    text_at(AT(28,61),gold,"Number + ENTER");
}

/* Protocol keys deliberately keep their original numbers in both columns. */
static void transfer_choice(uint8_t index,uint8_t row,uint8_t col){
    static const char *const names[]={
        "XMODEM","XMODEM 128","XMODEM 1K","ZMODEM","ZMODEM","XMODEM + ENTER"
    };
    static const char *const hints[]={
        "Sender already started","128-byte blocks","1024-byte blocks",
        "Single file or batch","Single file","Start sender with ENTER"
    };
    unsigned p=AT(row,col);
    uint8_t down=index==0||index==3||index==5;
    uint8_t key=video_attr(0,down?0x03f:0x0f4,0);
    video_fill(p,35,' ',video_attr(0x1ff,0x00a,0));
    video_fill(p,3,' ',key);video_cell(p+1,'1'+index,key);
    text_at(p+5,video_attr(0x1ff,0x00a,0),names[index]);
    text_at(p+COLS+5,video_attr(0x0ef,0,0),hints[index]);
}
void draw_transfer(uint8_t choice) NEXT_FASTCALL {
    uint8_t cyan=video_attr(0x03f,0,0),green=video_attr(0x0f4,0,0);
    uint8_t gold=video_attr(0x1f9,0,0),white=video_attr(0x1ff,0,0);
    uint8_t bar=header("FILE TRANSFER");
    if(choice){
        text_at(70,bar,choice=='1'||choice=='4'||choice=='6'?"DOWNLOAD":"UPLOAD");
        transfer_choice(choice-'1',3,4);
        text_at(AT(7,4),cyan,choice=='4'?"File names supplied by sender":"File name / path");
        video_fill(AT(11,2),76,196,cyan);
        text_at(AT(11,4),cyan," PROGRESS ");
        text_at(AT(27,4),gold,"BREAK  Cancel transfer");
        return;
    }
    text_at(AT(2,4),white,"Prepare the transfer on the BBS, then select a protocol.");
    video_fill(AT(5,3),35,196,cyan);
    video_fill(AT(5,42),35,196,green);
    text_at(AT(5,5),cyan," DOWNLOAD ");
    text_at(AT(5,44),green," UPLOAD ");
    transfer_choice(0,7,3);transfer_choice(1,7,42);
    transfer_choice(3,10,3);transfer_choice(2,10,42);
    transfer_choice(5,13,3);transfer_choice(4,13,42);
    video_fill(AT(17,3),74,196,cyan);
    text_at(AT(17,5),cyan," TRANSFER NOTES ");
    text_at(AT(19,5),gold,"XMODEM");
    text_at(AT(19,18),white,"Choose 6 if the BBS is waiting for ENTER to start.");
    text_at(AT(21,5),gold,"ZMODEM");
    text_at(AT(21,18),white,"Downloads use file names supplied by the BBS.");
    text_at(AT(23,5),gold,"SD CARD");
    text_at(AT(23,18),white,"Files use the current directory unless you enter a path.");
    video_fill(AT(26,3),74,196,cyan);
    action(4,'B',"Back",0x03f);
    text_at(AT(28,22),gold,"BREAK");
    text_at(AT(28,30),white,"Cancel transfer");
}
