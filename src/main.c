#include "atascii.h"
#include "platform.h"
#include "ansi.h"
#include "network.h"
#include "transfer.h"
#include "history.h"
#include <arch/zxn/esxdos.h>
#include "format.h"
#include <stdlib.h>
#include <string.h>
#include "screens.h"
#define BOOK "NEXTTERM.DIR"
#define TEMP "NEXTTERM.NEW"
#define BACK "NEXTTERM.BAK"
enum { PROMPT_PLAIN, PROMPT_SECRET, PROMPT_EDIT };
enum { ENTRY_DIRECT, ENTRY_ADD, ENTRY_EDIT };
static __at (0x6000) Entry entries[MAX_ENTRIES];
/* Spare ULA screen memory above the tilemap, below the AT buffers. */
static __at (0x5400) Entry edit;
static uint8_t count,local_echo,direct_echo=1;
static __at (0x5460) char password[65];
static __at (0x54a1) char message[100];
static __at (0x5505) char ssid[33];
static __at (0x5526) char number[8];
static __at (0x552e) char selected_name[65];
static void print(const char *s) NEXT_FASTCALL {ansi_text(s);}
static void nl(void){print("\r\n");}
static void title(const char *s) NEXT_FASTCALL {
    unsigned i;
    ansi_reset();
    print("\033[1;36mNEXTTERM\033[0m  ");print(s);
    nl();print("\033[36m");
    for(i=0;i<COLS;i++)ansi_feed('-');
    print("\033[0m");nl();
}
static int key_wait(void){int k;while(!(k=key_poll())){}return k;}
static int prompt(const char *label,char *out,uint8_t capacity,uint8_t mode){
    uint8_t n=0;int k;print(label);
    if(mode==PROMPT_EDIT){n=strlen(out);print(out);}
    ansi_cursor(1);
    while(1){
        k=key_wait();ansi_cursor(0);
        if(k==KEY_BREAK||k==KEY_MENU){out[0]=0;nl();return 0;}
        if(k==13){out[n]=0;nl();return 1;}
        if(k==8&&n){n--;print("\b \b");}
        else if(k>=32&&k<127&&n+1<capacity){out[n++]=k;ansi_feed(mode==PROMPT_SECRET?'*':k);}
        ansi_cursor(1);
    }
}
static void pause_(void){print("\r\nENTER / BREAK ...");while(1){int k=key_wait();if(k==13||k==KEY_BREAK||k==KEY_MENU)break;}}
static void status(const char *s) NEXT_FASTCALL {print("\r\n\033[1;33m");print(s);print("\033[0m\r\n");}
static int read_book(const char *file) NEXT_FASTCALL {
    uint8_t f=esx_f_open(file,ESX_MODE_READ|ESX_MODE_OPEN_EXIST),n,i;
    char magic[4];
    if(f==255)return 0;
    if(esx_f_read(f,magic,4)!=4||memcmp(magic,"NTD",3)||(magic[3]!='1'&&magic[3]!='2')||esx_f_read(f,&n,1)!=1||n>MAX_ENTRIES||
        esx_f_read(f,entries,n*sizeof(Entry))!=n*sizeof(Entry)){esx_f_close(f);return 0;}
    esx_f_close(f);
    for(i=0;i<n;i++){
        if(!memchr(entries[i].name,0,sizeof(entries[i].name))||!memchr(entries[i].host,0,sizeof(entries[i].host))||
            !entries[i].name[0]||!entries[i].host[0]||!entries[i].port||entries[i].flags>(magic[3]=='1'?1:7))return 0;
    }
    count=n;return 1;
}
static void load_book(void){count=0;if(!read_book(BOOK))read_book(BACK);}
static int save_book(void){
    uint8_t f,old;
    esx_f_unlink(TEMP);f=esx_f_open(TEMP,ESX_MODE_WRITE|ESX_MODE_OPEN_CREAT_NOEXIST);
    if(f==255)return 0;
    if(esx_f_write(f,"NTD2",4)!=4||esx_f_write(f,&count,1)!=1||
        esx_f_write(f,entries,count*sizeof(Entry))!=count*sizeof(Entry)){
        esx_f_close(f);esx_f_unlink(TEMP);return 0;
    }
    if(esx_f_close(f))return 0;
    old=esx_f_open(BOOK,ESX_MODE_READ|ESX_MODE_OPEN_EXIST);
    if(old!=255){
        esx_f_close(old);esx_f_unlink(BACK);
        if(esx_f_rename(BOOK,BACK))return 0;
    }
    if(esx_f_rename(TEMP,BOOK)){
        if(old!=255)esx_f_rename(BACK,BOOK);
        return 0;
    }
    return 1;
}
static unsigned parse_port(const char *s) NEXT_FASTCALL {
    unsigned long p=0;while(*s){if(*s<'0'||*s>'9')return 0;p=p*10+*s++-'0';if(p>65535)return 0;}return p;
}
static int choose_encoding(uint8_t choice) NEXT_FASTCALL {
    int k;
    uint8_t saved=reg_read(0x51);
    for(;;){
        reg_write(0x51,20);
        show_book_encoding(choice);
        reg_write(0x51,saved);
        k=key_wait();
        if(k==KEY_MENU||k==KEY_BREAK||k==27)return 0;
        if(k==13){edit.flags|=choice<<1;return 1;}
        if(k>='0'&&k<='3')choice=k-'0';
        if(k==KEY_RIGHT||k==KEY_DOWN)choice=(choice+1)&3;
        if(k==KEY_LEFT||k==KEY_UP)choice=(choice+3)&3;
    }
}
static int get_entry(uint8_t kind) NEXT_FASTCALL {
    uint8_t mode=kind==ENTRY_EDIT?PROMPT_EDIT:PROMPT_PLAIN;
    uint8_t form=kind!=ENTRY_DIRECT;
    uint8_t choice=mode?ENTRY_ENCODING(&edit):encoding_mode+1;
    if(!mode)memset(&edit,0,sizeof(edit));
    if(form&&(!prompt("\033[9;16H\033[1;37m",edit.name,sizeof(edit.name),mode)||!edit.name[0]))return 0;
    if(!prompt(form?"\033[12;16H":"Host / IP: ",edit.host,sizeof(edit.host),mode)||!edit.host[0])return 0;
    if(mode)format_number(number,edit.port,0);
    if(!prompt(form?"\033[15;16H":"Port (23): ",number,sizeof(number),mode))return 0;
    edit.port=*number?parse_port(number):23;
    if(!edit.port){status("Invalid port.");return 0;}
    if(mode){number[0]=ENTRY_TELNET(&edit)?'T':'R';number[1]=0;}
    if(!prompt(form?"\033[18;16H":"Mode: [T]elnet / [R]aw (T): ",number,sizeof(number),mode))return 0;
    edit.flags=number[0]!='r'&&number[0]!='R';
    return !form||choose_encoding(choice);
}
static void dial(const Entry *e) NEXT_FASTCALL {
    if(ENTRY_ENCODING(e))encoding_mode=ENTRY_ENCODING(e)-1;
    status("Connecting via ESP...");
    if(esp_connect(e->host,e->port,ENTRY_TELNET(e))){
        ansi_reset();return;
    }
    status("Connect failed. Check Wi-Fi, host, port, ESP.");wait_for_menu_key();
}
static void book_screen(uint8_t view,const Entry *entry){
    /* Map the directory renderer only while drawing. Restore the ROM before input or DOS calls. */
    uint8_t saved=reg_read(0x51);
    ansi_reset();
    reg_write(0x51,20);
    draw_directory(view,entry,count);
    reg_write(0x51,saved);
    if(view==BOOK_DELETE||view==BOOK_CONNECT)print("\033[9;5H");
}
static void directory(void){
    unsigned k,n;
    while(!connected){
        book_screen(BOOK_LIST,entries);
        k=key_wait();
        if(k>='A'&&k<='Z')k|=32;
        if(k=='b'||k==KEY_BREAK||k==KEY_MENU)return;
        if(k=='a'){
            book_screen(BOOK_ADD,entries);
            if(count==MAX_ENTRIES){status("Directory full.");pause_();continue;}
            if(get_entry(ENTRY_ADD)){
                entries[count++]=edit;
                if(!save_book()){count--;status("Directory save failed.");pause_();}
            }
        }else if(k=='d'||k=='c'||k=='e'||(k>='0'&&k<='9')){
            uint8_t mode=PROMPT_PLAIN;
            if(k>='0'&&k<='9'){
                number[0]=k;number[1]=0;
                mode=PROMPT_EDIT;k='c';
            }
            print("\033[29;1H\033[J\033[29;3H");
            if(!prompt("Entry number: ",number,sizeof(number),mode))continue;
            n=parse_port(number);if(!n||n>count)continue;n--;
            if(k=='c'){book_screen(BOOK_CONNECT,&entries[n]);dial(&entries[n]);return;}
            else {
                if(k=='e'){
                    edit=entries[n];book_screen(BOOK_EDIT,&edit);
                    if(!get_entry(ENTRY_EDIT))continue;
                }else{
                    book_screen(BOOK_DELETE,&entries[n]);
                    if(!prompt("Delete entry? [y/N]: ",number,sizeof(number),0)||(number[0]!='y'&&number[0]!='Y'))continue;
                }
                /* Reuse the message buffer to keep the original entry until saved. */
                memcpy(message,&entries[n],sizeof(Entry));
                if(k=='e')entries[n]=edit;
                else {memmove(entries+n,entries+n+1,(count-n-1)*sizeof(Entry));count--;}
                if(!save_book()){
                    if(k=='d'){memmove(entries+n+1,entries+n,(count-n)*sizeof(Entry));count++;}
                    memcpy(&entries[n],message,sizeof(Entry));
                    status("Directory save failed.");pause_();
                }
            }
        }
    }
}
static void wifi(void){
    title("WI-FI SETUP");
    if(!prompt("SSID: ",ssid,sizeof(ssid),0)||!*ssid)return;
    if(!prompt("Password: ",password,sizeof(password),1))return;
    status("Joining Wi-Fi...");
    if(esp_join(ssid,password))status("Wi-Fi connected.");else status("Wi-Fi join failed.");
    memset(password,0,sizeof(password));pause_();
}
static void transfer_screen(uint8_t choice) NEXT_FASTCALL {
    uint8_t saved=reg_read(0x51);
    ansi_reset();
    reg_write(0x51,20);
    draw_transfer(choice);
    reg_write(0x51,saved);
}
uint8_t transfer_mode='4';
static void transfer_menu(void){
    int k,ok=0;
    transfer_screen(0);
    k=key_wait();
    if(k==13)k=transfer_mode;
    if(k<'1'||k>'6')return;
    transfer_mode=k;
    status_update();
    transfer_screen(k);
    if(k!='4'&&(!prompt("\033[9;5H\033[1;37m",selected_name,sizeof(selected_name),0)||!*selected_name))return;
    print("\033[0m\033[12;1H");
    status("Transferring...");
    switch(k){
        case '1':case '6':ok=xmodem_receive(selected_name,k=='6');break;
        case '2':ok=xmodem_send(selected_name,0);break;
        case '3':ok=xmodem_send(selected_name,1);break;
        case '4':ok=zmodem_receive();break;
        case '5':ok=zmodem_send(selected_name);break;
    }
    net_flush();
    status(ok?"Transfer complete.":"Transfer failed / cancelled.");pause_();
}
static void save_text(void){
    unsigned n;
    if(!prompt("Save text as: ",selected_name,sizeof(selected_name)-4,0)||!*selected_name)return;
    n=strlen(selected_name);
    if(n<4||selected_name[n-4]!='.'||(selected_name[n-3]|32)!='t'||
        (selected_name[n-2]|32)!='x'||(selected_name[n-1]|32)!='t')strcat(selected_name,".txt");
    status(history_save(selected_name)?"Buffer saved.":"Save failed: file exists or disk error.");
    pause_();
}
static void clear_text(void){
    if(prompt("Clear text buffer? [y/N]: ",number,sizeof(number),0)&&
        (number[0]=='y'||number[0]=='Y'))history_clear();
}
static void browse_text(void){
    int k;
    history_begin();
    while(history_key(k=key_wait())){}
    history_end();
}
uint8_t encoding_mode;
static void next_encoding(void){
    if(++encoding_mode>PETSCII_MODE)encoding_mode=ANSI_MODE;
}
static void set_encoding(void){
    ansi_reset();
    if(encoding_mode==ATASCII_MODE){
        /* PAL reference screen: RGB (3,88,106) and (78,176,192), rounded to RGB333. */
        const uint16_t paper=0x013,ink=0x0ad;
        at_normal=video_attr(ink,paper,0);
        at_inverse=video_attr(paper,ink,0);
    }
    bank_action(ANSI_FONT+encoding_mode);
}
static uint8_t session_menu(uint8_t direct) NEXT_FASTCALL {
    uint8_t *echo=direct?&direct_echo:&local_echo;
    int k;
    for(;;){
        uint8_t saved=reg_read(0x51);
        ansi_reset();
        reg_write(0x51,20);
        draw_session(direct,*echo);
        reg_write(0x51,saved);
        k=key_wait();
        if(k>='A'&&k<='Z')k|=32;
        if(!direct&&k=='t')return 3;
        if(!direct&&k=='b')bell_enabled^=1;
        if(k=='r'||k==KEY_MENU||k==KEY_BREAK)return 0;
        if(k=='h')return 2;
        if(k=='s'||k=='x'||k=='d')print(direct?"\033[17;1H\033[J\033[18;5H":"\033[18;1H\033[J\033[19;5H");
        if(k=='s')save_text();
        if(k=='x')clear_text();
        if(k=='f')transfer_menu();
        if(k=='e')*echo^=1;
        if(direct&&k=='q')return 1;
        if(!direct&&k=='d'){
            status("Disconnecting...");esp_disconnect();return 1;
        }
    }
}
static void terminal(uint8_t direct) NEXT_FASTCALL {
    uint8_t *echo=direct?&direct_echo:&local_echo;
    int c,k;uint8_t zstate=0,viewing=0;
    static const uint8_t zstart[]={24,'B','0','0'};
    uint16_t last_cursor=0,last_z=0;uint8_t cursor=1;
    if(encoding_mode&&!direct)set_encoding();
    while(direct||connected||net_pending()){
        uint8_t budget=128;
        while(budget--&&(c=net_get())>=0){
            if(encoding_mode&&!direct){bank_action(c);continue;}
            if(zstate&&c==zstart[zstate-1]){
                last_z=ticks();
                if(++zstate>sizeof(zstart)){
                    zstate=0;ansi_cursor(0);
                    transfer_mode='4';
                    status_update();
                    status("ZMODEM download...");
                    status(zmodem_receive()?"Transfer complete.":"Transfer failed / cancelled.");pause_();
                }
            }else{
                uint8_t i;for(i=1;i<zstate;i++)ansi_receive(zstart[i-1]);zstate=0;
                /* Display ordinary ZPAD characters immediately, and recognize
                   the initiation after one or more pads (with or without parity). */
                if((c&127)=='*'){zstate=1;last_z=ticks();}
                ansi_receive(c);
            }
        }
        /* A TCP packet boundary can split the initiation over several frames. */
        if(zstate&&(uint16_t)(ticks()-last_z)>100){uint8_t i;for(i=1;i<zstate;i++)ansi_receive(zstart[i-1]);zstate=0;}
        if(!direct&&!connected){if(net_pending())continue;break;}
        k=key_poll();
        if(viewing||direct||encoding_mode){
            if(k==KEY_BBS_PAGE_UP)k=KEY_PAGE_UP;
            if(k==KEY_BBS_PAGE_DOWN)k=KEY_PAGE_DOWN;
        }
        if(viewing){
            if(k&&!history_key(k)){history_end();viewing=0;}
        }else if(k==KEY_PAGE_UP||k==KEY_PAGE_DOWN){
            history_begin();viewing=1;
            if(k==KEY_PAGE_UP)history_key(k);
        }else if(k==KEY_MENU){
            uint8_t exit_terminal;
            if(encoding_mode&&!direct){bank_action(CURSOR_OFF);bank_action(SUSPEND_KEYS);}
            ansi_cursor(0);ansi_menu_enter();exit_terminal=session_menu(direct);ansi_menu_exit();
            if(exit_terminal==1)break;
            if(encoding_mode&&!direct)bank_action(RESUME_KEYS);
            if(exit_terminal==3){zstate=0;next_encoding();set_encoding();net_resize();}
            if(exit_terminal==2){history_begin();viewing=1;}
        }else if(k==KEY_BREAK){
            if(direct){
                delay_frames(70);uart_text("+++");delay_frames(70);
                net_direct_begin();status("+++ sent");
            }else net_put(3);
        }else if(k){
            if(encoding_mode&&!direct){
                k=bank_action(AT_KEY+k);
                if(k<256){net_put(k);if(*echo)bank_action(k);}
                continue;
            }
            if(direct&&k<256)net_direct_input(k);
            else ansi_key(k);
            if(*echo&&k<256){
                if(direct&&k==8){ansi_receive(8);print(" \b");}
                else {ansi_receive(k);if(k==13)ansi_receive(10);}
            }
        }
        if((uint16_t)(ticks()-last_cursor)>=25){
            last_cursor=ticks();cursor^=1;
            if(encoding_mode&&!direct)bank_action(CURSOR_OFF+cursor);
            else{video_blink(cursor);ansi_cursor(cursor);}
        }
    }
    if(viewing)history_end();
    if(!direct){
        if(encoding_mode)bank_action(CURSOR_OFF);
        else ansi_cursor(0);
        wait_for_menu_key();
        if(encoding_mode)bank_action(ANSI_FONT);
    }
}
void main(void){
    int k;hardware_init();video_init();ansi_reset();load_book();
    for(;;){
        ansi_reset();
        bank_action(MAIN_MENU);
        k=key_wait();
        if(k=='t'||k=='T')next_encoding();
        else if(k=='b'||k=='B')bell_enabled^=1;
        else if(k=='w'||k=='W')wifi();
        else if(k=='p'||k=='P')directory();
        else if(k=='h'||k=='H'||k==KEY_PAGE_UP||k==KEY_PAGE_DOWN||k==KEY_BBS_PAGE_UP||k==KEY_BBS_PAGE_DOWN)browse_text();
        else if(k=='s'||k=='S')save_text();
        else if(k=='x'||k=='X')clear_text();
        else if(k=='c'||k=='C'){title("CONNECT");if(get_entry(ENTRY_DIRECT))dial(&edit);}
        else if(k=='a'||k=='A'){
            title("DIRECT ESP / AT TERMINAL");
            print("ENTER CR+LF | BREAK +++ | EDIT menu\r\n\r\n");
            net_direct_begin();terminal(1);net_direct_end();
        }
        if(connected)terminal(0);
    }
}
