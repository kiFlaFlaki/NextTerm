#include "platform.h"
#include "network.h"
#include <string.h>
#include "format.h"
#include <intrinsic.h>
uint8_t connected;
#include "atascii.h"
static uint8_t telnet_mode,tn_state,tn_cmd,tn_opt,tn_sub,packet_raw;
static uint8_t tn_local[8],tn_remote[8];
static uint8_t direct,manual_connected,notice_len,direct_len;
static char notice[8];
static uint16_t incoming,queue_head,queue_tail;
static uint8_t txlen;
#ifdef __SDCC
/* Unused area of the ULA screen, above the 80x32 tilemap. */
static __at (0x5580) char connected_site[101];
static __at (0x5800) char cmd[180];
static __at (0x58b4) char line[96];
static __at (0x68c0) uint8_t tx[64];
#else
static char connected_site[101],cmd[180],line[96];
static uint8_t tx[64];
#endif
enum { MODEM_PROMPT=256, MODEM_SENT, MODEM_OK, MODEM_FAIL };

/* TCP is used in normal AT mode so the ESP never reconnects by itself.
   Count +IPD payload bytes before interpreting any modem response. */
static int modem_get(void){
    int c;
    while((c=uart_get())>=0){
        if(incoming){incoming--;return c;}
        if(c=='>'&&!notice_len)return MODEM_PROMPT;
        if(c==':'&&notice_len>5&&!memcmp(line,"+IPD,",5)){
            uint8_t i;
            for(i=5;i<notice_len&&line[i]>='0'&&line[i]<='9';i++)incoming=incoming*10+line[i]-'0';
            notice_len=0;continue;
        }
        if(c==13||c==10){
            line[notice_len]=0;notice_len=0;
            if(!strcmp(line,"CLOSED")||!strcmp(line,"WIFI DISCONNECT")){
                connected=0;connected_site[0]=0;txlen=0;return MODEM_FAIL;
            }
            if(!strcmp(line,"SEND OK"))return MODEM_SENT;
            if(!strcmp(line,"OK"))return MODEM_OK;
            if(!strcmp(line,"ERROR")||!strcmp(line,"SEND FAIL"))return MODEM_FAIL;
        }else if(notice_len<sizeof(line)-1&&(notice_len||c!=' '))line[notice_len++]=c;
    }
    return -1;
}

/* Use the disabled Layer 2 screen pages to retain data received while
   waiting for the ESP's CIPSEND prompt or acknowledgement. */
static uint8_t queue_byte(uint16_t pos,int c){
    uint8_t saved=reg_read(0x51),value;
    uint8_t *p=(uint8_t*)(0x2000+(pos&8191));
    intrinsic_di();reg_write(0x51,22+(pos>>13));
    if(c>=0)*p=c;
    value=*p;reg_write(0x51,saved);intrinsic_ei();return value;
}
static int modem_wait(int expected,unsigned frames){
    uint16_t start=ticks(),next;int c;
    while((uint16_t)(ticks()-start)<frames){
        c=modem_get();
        if(c==expected)return 1;
        if(c==MODEM_FAIL)return 0;
        if(c>=0&&c<256){
            next=(queue_head+1)&16383;
            if(next==queue_tail){uart_rx_error=1;return 0;}
            queue_byte(queue_head,c);queue_head=next;
        }
    }
    return 0;
}
static int wait_reply(const char *expected,unsigned frames) {
    unsigned n=0;uint16_t start=ticks();int c;
    line[0]=0;
    while((uint16_t)(ticks()-start)<frames) {
        c=uart_get();if(c<0)continue;
        if(c=='>') { if(*expected=='>')return 1; }
        if(c=='\r') continue;
        if(c=='\n') {
            line[n]=0;
            if(!strcmp(line,expected)) return 1;
            if(!strcmp(line,"ERROR")||!strcmp(line,"FAIL")||!strcmp(line,"SEND FAIL"))return 0;
            n=0;
        } else if(n<sizeof(line)-1)line[n++]=c;
    }
    return 0;
}
static void drain(void) { while(uart_get()>=0){} }
static int at(const char *s,const char *result,unsigned frames) {
    uart_text(s);uart_text("\r\n");return wait_reply(result,frames);
}
static int command_mode(void) {
    drain();
    if(at("AT","OK",50))return 1;
    delay_frames(70);uart_text("+++");delay_frames(70);drain();
    return at("AT","OK",100);
}
static int quote_ok(const char *s) {
    while(*s){if(*s=='"'||*s=='\\'||*s<32)return 0;s++;}return 1;
}
int esp_join(const char *ssid,const char *password) {
    char *p;
    if(!quote_ok(ssid)||!quote_ok(password)||strlen(ssid)>32||strlen(password)>64)return 0;
    direct=manual_connected=0;connected_site[0]=0;
    if(!command_mode()||!at("ATE0","OK",100))return 0;
    if(!at("AT+CWMODE=1","OK",150))return 0;
    p=format_text(cmd,"AT+CWJAP=\"");p=format_text(p,ssid);
    p=format_text(p,"\",\"");p=format_text(p,password);format_text(p,"\"");
    return at(cmd,"OK",1800);
}
int esp_connect(const char *host,unsigned port,uint8_t telnet) {
    char *p;
    if(!*host||!port||strlen(host)>100||!quote_ok(host))return 0;
    direct=manual_connected=0;connected_site[0]=0;
    if(!command_mode()||!at("ATE0","OK",100))return 0;
    if(!at("AT+CIPMODE=0","OK",100))return 0;
    at("AT+CIPCLOSE","OK",100);
    if(!at("AT+CIPMUX=0","OK",100))return 0;
    at("AT+CIPDINFO=0","OK",100);
    p=format_text(cmd,"AT+CIPSTART=\"TCP\",\"");p=format_text(p,host);
    p=format_text(p,"\",");format_number(p,port,0);
    uart_rx_error=0;
    notice_len=txlen=0;incoming=queue_head=queue_tail=0;
    uart_text(cmd);uart_text("\r\n");
    connected=1;
    if(!modem_wait(MODEM_OK,1000)){esp_disconnect();return 0;}
    telnet_mode=telnet;tn_state=packet_raw=0;tn_sub=0;
    memset(tn_local,0,sizeof(tn_local));memset(tn_remote,0,sizeof(tn_remote));
    strcpy(connected_site,host);
    connected=1;
    return 1;
}
void esp_disconnect(void) {
    if(!connected)return;
    connected=0;connected_site[0]=0;
    txlen=0;at("AT+CIPCLOSE","OK",100);
}
void net_direct_begin(void) {
    telnet_mode=packet_raw=0;tn_state=0;direct=1;notice_len=direct_len=0;
    if(!manual_connected)connected_site[0]=0;
}
void net_direct_end(void){direct=0;}
uint8_t net_is_connected(void){return connected||manual_connected;}
uint8_t net_pending(void){return queue_head!=queue_tail;}
const char *net_connected_site(void){return connected_site;}
const char *net_encoding(void){
    if(direct)return "ASCII";
    return encoding_mode==PETSCII_MODE?"PETSCII":encoding_mode?"ATASCII":"ANSI";
}
/* Remember the quoted remote host of a manually entered AT+CIPSTART. */
void net_direct_input(uint8_t c){
    if(c==13){
        if(!manual_connected){
            cmd[direct_len]=0;
            if(!strncmp(cmd,"AT+CIPSTART=",12)){
                char *p=cmd+12,*end;
                uint8_t i;
                connected_site[0]=0;
                for(i=0;i<3;i++){
                    p=strchr(p,'"');if(!p)break;p++;
                }
                if(i==3&&(end=strchr(p,'"'))!=0){
                    unsigned n=end-p;if(n>100)n=100;
                    memcpy(connected_site,p,n);connected_site[n]=0;
                }
            }
        }
        direct_len=0;uart_text("\r\n");return;
    }
    if(!manual_connected){
        if(c==8){if(direct_len)direct_len--;}
        else if(c>=32&&c<127&&direct_len<sizeof(cmd)-1)cmd[direct_len++]=c;
    }
    uart_put(c);
}
static void modem_notice(uint8_t c){
    if(c==13||c==10){
        if(notice_len==7&&!memcmp(notice,"CONNECT",7))manual_connected=1;
        if(notice_len==6&&!memcmp(notice,"CLOSED",6)){
            manual_connected=0;connected_site[0]=0;
        }
        if(!manual_connected&&notice_len==5&&!memcmp(notice,"ERROR",5))connected_site[0]=0;
        notice_len=0;
    }else if(notice_len<sizeof(notice)) notice[notice_len++]=c;
}
void net_flush(void){
    uint8_t i,n=txlen;
    if(!n||!connected)return;
    format_number(format_text(cmd,"AT+CIPSEND="),n,0);
    uart_text(cmd);uart_text("\r\n");
    if(modem_wait(MODEM_PROMPT,150)){
        for(i=0;i<n;i++)uart_put(tx[i]);
        txlen=0;
        if(modem_wait(MODEM_SENT,300))return;
    }
    esp_disconnect();
}
static void net_raw_put(uint8_t c){
    if(direct){uart_put(c);return;}
    if(!connected)return;
    tx[txlen++]=c;
    if(txlen==sizeof(tx))net_flush();
}
static int transport_get(void){
    int c;
    if(direct){c=uart_get();if(c>=0)modem_notice(c);return c;}
    net_flush();
    if(queue_tail!=queue_head){
        c=queue_byte(queue_tail,-1);queue_tail=(queue_tail+1)&16383;return c;
    }
    while(connected&&(c=modem_get())>=0){if(c<256)return c;}
    return -1;
}
static void tn_reply(uint8_t cmd,uint8_t opt) {
    /* Telnet protocol framing must bypass escaped application output. */
    net_raw_put(255);net_raw_put(cmd);net_raw_put(opt);
}
void net_binary(void){
    if(telnet_mode){
        if(!tn_local[0]){tn_local[0]=1;tn_reply(251,0);}
        if(!tn_remote[0]){tn_remote[0]=1;tn_reply(253,0);}
    }
}
/* In case a BBS sends unescaped binary data, XMODEM can retry a block
   without Telnet decoding. Headers/control traffic still use normal Telnet. */
void net_packet_raw(uint8_t on) NEXT_FASTCALL {packet_raw=on;}
static int opt_index(uint8_t opt) {
    switch(opt){case 0:return 0;case 1:return 1;case 3:return 2;case 24:return 3;case 31:return 4;}
    return -1;
}
void net_resize(void) {
    if(!telnet_mode||!tn_local[4])return;
    net_raw_put(255);net_raw_put(250);net_raw_put(31);
    net_raw_put(0);net_raw_put(encoding_mode?40:COLS);net_raw_put(0);net_raw_put(encoding_mode==PETSCII_MODE?25:encoding_mode?24:ROWS);
    net_raw_put(255);net_raw_put(240);
}
static void negotiate(uint8_t opt) {
    int i=opt_index(opt);
    if(tn_cmd==253) {
        if(i>=0&&opt!=1) {
            if(!tn_local[i]){tn_reply(251,opt);tn_local[i]=1;if(opt==31)net_resize();}
        } else tn_reply(252,opt);
    } else if(tn_cmd==251) {
        if(opt==0||opt==1||opt==3) {
            if(!tn_remote[i]){tn_reply(253,opt);tn_remote[i]=1;}
        } else tn_reply(254,opt);
    } else if(i>=0 && tn_cmd==254 && tn_local[i]) {
        tn_reply(252,opt);tn_local[i]=0;
    } else if(i>=0 && tn_cmd==252 && tn_remote[i]) {
        tn_reply(254,opt);tn_remote[i]=0;
    }
}
int net_get(void) {
    int c;
    while((c=transport_get())>=0) {
        if(!telnet_mode||packet_raw)return c;
        switch(tn_state) {
            case 0:if(c!=255)return c;tn_state=1;break;
            case 1:
                if(c==255){tn_state=0;return c;}
                if(c>=251&&c<=254){tn_cmd=c;tn_state=2;}
                else if(c==250){tn_state=3;tn_sub=0;}
                else tn_state=0;
                break;
            case 2:negotiate(c);tn_state=0;break;
            case 3:tn_opt=c;tn_state=4;break;
            case 4:if(c==255)tn_state=5;else if(c==1)tn_sub=1;break;
            case 5:
                if(c==240) {
                    if(tn_opt==24&&tn_sub) {
                        net_raw_put(255);net_raw_put(250);net_raw_put(24);net_raw_put(0);
                        net_text(encoding_mode==PETSCII_MODE?"C64":"XTERM");net_raw_put(255);net_raw_put(240);
                    }
                    tn_state=0;
                } else tn_state=4;
                break;
        }
    }
    return -1;
}
void net_put(uint8_t c) NEXT_FASTCALL {
    net_raw_put(c);if(telnet_mode&&c==255)net_raw_put(c);
}
void net_text(const char *s) NEXT_FASTCALL {while(*s)net_put(*s++);}
int net_wait(unsigned frames) NEXT_FASTCALL {
    uint16_t start=ticks();int c;
    do{
        c=net_get();if(c>=0)return c;
        if(!direct&&!connected)return -2;
        if(key_poll()==KEY_BREAK)return -2;
    }while((uint16_t)(ticks()-start)<frames);
    return -1;
}
