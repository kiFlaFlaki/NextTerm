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
#define MAX_ENTRIES 24
#define BOOK "NEXTTERM.DIR"
#define TEMP "NEXTTERM.NEW"
#define BACK "NEXTTERM.BAK"
enum { PROMPT_PLAIN, PROMPT_SECRET, PROMPT_EDIT };
enum { ENTRY_DIRECT, ENTRY_ADD, ENTRY_EDIT };
typedef struct {char name[25];char host[65];uint16_t port;uint8_t telnet;} Entry;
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
    if(s){
        print("\033[1;36mNEXTTERM\033[0m  ");print(s);
    }else{
        print("\033[1;36mNextTerm v1.00\033[0m\033[1;71HkiFla 2026");
    }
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
    if(esx_f_read(f,magic,4)!=4||memcmp(magic,"NTD1",4)||esx_f_read(f,&n,1)!=1||n>MAX_ENTRIES||
        esx_f_read(f,entries,n*sizeof(Entry))!=n*sizeof(Entry)){esx_f_close(f);return 0;}
    esx_f_close(f);
    for(i=0;i<n;i++){
        if(!memchr(entries[i].name,0,sizeof(entries[i].name))||!memchr(entries[i].host,0,sizeof(entries[i].host))||
            !entries[i].name[0]||!entries[i].host[0]||!entries[i].port||entries[i].telnet>1)return 0;
    }
    count=n;return 1;
}
static void load_book(void){count=0;if(!read_book(BOOK))read_book(BACK);}
static int save_book(void){
    uint8_t f,old;
    esx_f_unlink(TEMP);f=esx_f_open(TEMP,ESX_MODE_WRITE|ESX_MODE_OPEN_CREAT_NOEXIST);
    if(f==255)return 0;
    if(esx_f_write(f,"NTD1",4)!=4||esx_f_write(f,&count,1)!=1||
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
static int get_entry(uint8_t kind) NEXT_FASTCALL {
    uint8_t mode=kind==ENTRY_EDIT?PROMPT_EDIT:PROMPT_PLAIN;
    if(!mode)memset(&edit,0,sizeof(edit));
    if(kind!=ENTRY_DIRECT&&(!prompt("Name: ",edit.name,sizeof(edit.name),mode)||!edit.name[0]))return 0;
    if(!prompt("Host / IP: ",edit.host,sizeof(edit.host),mode)||!edit.host[0])return 0;
    if(mode)format_number(number,edit.port,0);
    if(!prompt("Port (23): ",number,sizeof(number),mode))return 0;
    edit.port=*number?parse_port(number):23;
    if(!edit.port){status("Invalid port.");return 0;}
    if(mode){number[0]=edit.telnet?'T':'R';number[1]=0;}
    if(!prompt("Mode: [T]elnet / [R]aw (T): ",number,sizeof(number),mode))return 0;
    edit.telnet=number[0]!='r'&&number[0]!='R';return 1;
}
static void dial(const Entry *e) NEXT_FASTCALL {
    status("Connecting via ESP...");
    if(esp_connect(e->host,e->port,e->telnet)){
        ansi_reset();return;
    }
    status("Connect failed. Check Wi-Fi, host, port, ESP.");wait_for_menu_key();
}
static void directory(void){
    unsigned i,k,n;
    while(!connected){
        title("DIALING DIRECTORY");
        for(i=0;i<count;i++){
            char *p=message;
            if(i<9)*p++=' ';
            p=format_number(p,i+1,0);p=format_text(p,"  ");
            p=format_text(p,entries[i].name);
            while(p<message+28)*p++=' ';
            *p++=' ';*p++=' ';
            p=format_text(p,entries[i].host);if(p>message+70)p=message+70;
            *p++=':';p=format_number(p,entries[i].port,0);*p++=' ';
            *p++=entries[i].telnet?'T':'R';*p=0;
            print(message);nl();
        }
        if(!count)print("No entries.\r\n");
        print("\r\nNumber+ENTER connects | [A] Add [E] Edit [D] Delete [C] Connect [B] Back\r\n");
        k=key_wait();
        if(k>='A'&&k<='Z')k|=32;
        if(k=='b'||k==KEY_BREAK||k==KEY_MENU)return;
        if(k=='a'){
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
            if(!prompt("Entry number: ",number,sizeof(number),mode))continue;
            n=parse_port(number);if(!n||n>count)continue;n--;
            if(k=='c'){dial(&entries[n]);return;}
            else {
                if(k=='e'){
                    edit=entries[n];title("EDIT ENTRY");
                    if(!get_entry(ENTRY_EDIT))continue;
                }else if(!prompt("Delete entry? [y/N]: ",number,sizeof(number),0)||(number[0]!='y'&&number[0]!='Y'))continue;
                /* Reuse the directory display buffer to keep the original entry until saved. */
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
static void transfer_menu(void){
    int k,ok=0;title("FILE TRANSFER");
    print("Start transfer on BBS.\r\n\r\n"
          "[1] XMODEM download       [2] XMODEM upload (128)\r\n"
          "[3] XMODEM-1K upload      [4] ZMODEM download\r\n"
          "[5] ZMODEM upload         [6] XMODEM download + ENTER\r\n"
          "[B] Back\r\n\r\nBREAK cancels. Files: current SD directory.\r\n");
    k=key_wait();
    if(k<'1'||k>'6')return;
    if(k!='4'&&(!prompt("File name / path: ",selected_name,sizeof(selected_name),0)||!*selected_name))return;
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
static void encoding_menu(void){
    print(encoding_mode==PETSCII_MODE?"[T] Encoding: PETSCII 40x25\r\n":encoding_mode?"[T] Encoding: ATASCII 40x24\r\n":"[T] Encoding: ANSI / CP437\r\n");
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
        title(direct?"DIRECT AT":"ONLINE");
        print("[R] Return to terminal\r\n[F] File transfer\r\n[E] Toggle local echo\r\n[H] View text buffer\r\n[S] Save text buffer\r\n[X] Clear text buffer\r\n");
        if(!direct)encoding_menu();
        print(direct?"[Q] Exit to main menu\r\n":"[D] Disconnect\r\n");
        print("\r\nLocal echo: ");print(*echo?"ON":"OFF");nl();
        if(uart_rx_error)print("UART RX: FIFO full / error.\r\n");
        k=key_wait();
        if(!direct&&(k=='t'||k=='T'))return 3;
        if(k=='r'||k=='R'||k==KEY_MENU||k==KEY_BREAK)return 0;
        if(k=='h'||k=='H')return 2;
        if(k=='s'||k=='S')save_text();
        if(k=='x'||k=='X')clear_text();
        if(k=='f'||k=='F')transfer_menu();
        if(k=='e'||k=='E')*echo^=1;
        if(direct&&(k=='q'||k=='Q'))return 1;
        if(!direct&&(k=='d'||k=='D')){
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
        title(NULL);
        print("\r\n[C] Connect to host\r\n"
              "[P] Dialing directory\r\n"
              "[A] Direct ESP / AT terminal\r\n");
        encoding_menu();
        print("[H] View text buffer\r\n[S] Save text buffer\r\n[X] Clear text buffer\r\n\r\n"
              "[W] Configure Wi-Fi\r\n\r\n"
              "EDIT    Online menu\r\n"
              "TRUE / INV VIDEO   Scroll buffer\r\n"
              "DELETE  Backspace\r\n"
              "ESC     EXTEND / CAPS SHIFT+9\r\n"
              "CAPS+SYMBOL+letter  Ctrl-letter\r\n"
              "BREAK   Ctrl-C / cancel\r\n\r\n");
        k=key_wait();
        if(k=='t'||k=='T')next_encoding();
        else if(k=='w'||k=='W')wifi();
        else if(k=='p'||k=='P')directory();
        else if(k=='h'||k=='H'||k==KEY_PAGE_UP||k==KEY_PAGE_DOWN)browse_text();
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
