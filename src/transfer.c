#include "transfer.h"
#include "network.h"
#include "platform.h"
#include "ansi.h"
#include <arch/zxn/esxdos.h>
#include <string.h>
#include "format.h"
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>
#ifdef __SDCC
#define FILE_EXISTS ESX_EEXIST
#else
#define FILE_EXISTS EEXIST
#endif
#define SOH 1
#define STX 2
#define EOT 4
#define ACK 6
#define NAK 21
#define CAN 24
#define WAIT 600
#define BAD 255
#define UNKNOWN_SIZE 0xffffffffUL
#ifdef __SDCC
static __at (0x6900) uint8_t buf[1024];
#else
static uint8_t buf[1024];
#endif
static uint16_t crc16(uint16_t crc,uint8_t c){
    uint8_t i;crc^=(uint16_t)c<<8;
    for(i=0;i<8;i++)crc=(crc&0x8000)?(crc<<1)^0x1021:crc<<1;
    return crc;
}
static uint32_t crc32(uint32_t crc,uint8_t c){
    uint8_t i;crc^=c;for(i=0;i<8;i++)crc=(crc&1)?(crc>>1)^0xedb88320UL:crc>>1;return crc;
}
static void cancel(void){uint8_t i;for(i=0;i<8;i++)net_put(CAN);for(i=0;i<8;i++)net_put(8);net_flush();}
static uint8_t open_read(const char *n) NEXT_FASTCALL {return esx_f_open(n,ESX_MODE_READ|ESX_MODE_OPEN_EXIST);}
static uint8_t open_write(const char *n) NEXT_FASTCALL {return esx_f_open(n,ESX_MODE_WRITE|ESX_MODE_OPEN_CREAT_NOEXIST);}
static int read_byte(void){return net_wait(WAIT);}
static void show_number(uint32_t bytes) NEXT_FASTCALL {
    char number[11];
    format_number(number,bytes,0);ansi_text(number);
}
static void progress(uint32_t bytes) NEXT_FASTCALL {
    ansi_text("\rTransferred: ");show_number(bytes);ansi_text(" bytes\033[K");
}
/* A BBS may have queued a message before starting the binary transfer. */
static int x_header(unsigned frames){
    uint16_t start=ticks();int c;
    do{
        c=net_wait(frames);
        if(c<0||c==SOH||c==STX||c==EOT||c==CAN)return c;
    }while((uint16_t)(ticks()-start)<frames);
    return -1;
}
static void x_error(const char *reason,unsigned got,unsigned expected){
    ansi_text("\r");ansi_text(reason);ansi_text(" ");
    show_number(got);ansi_feed('/');show_number(expected);
    if(uart_rx_error)ansi_text(" UART ERR");
    ansi_text("\033[K\r\n");
}
/* After a corrupt or incomplete packet, wait for the sender to go idle
   before requesting retransmission. This avoids treating its tail as a header. */
static int x_purge(void){
    uint16_t start=ticks();int c;
    do{c=net_wait(20);}while(c>=0&&(uint16_t)(ticks()-start)<100);
    net_packet_raw(0);return c!=-2;
}
int xmodem_send(const char *name,int use_1k){
    uint8_t fd=open_read(name),seq=1,sum,crc_mode;uint16_t size,i,count,crc;int c,retry,ok=0;
    uint32_t sent=0;
    if(fd==BAD)return 0;
    net_binary();progress(0);
    for(retry=0;retry<12;retry++){
        c=read_byte();if(c=='C'||c==NAK)break;if(c==CAN||c==-2)goto done;
    }
    if(retry==12)goto done;crc_mode=c=='C';
    size=use_1k&&crc_mode?1024:128;
    while(1){
        count=esx_f_read(fd,buf,size);if(count==65535||count>size)goto done;
        if(!count)break;
        memset(buf+count,0x1a,size-count);crc=0;sum=0;
        for(i=0;i<size;i++){crc=crc16(crc,buf[i]);sum+=buf[i];}
        for(retry=0;retry<10;retry++){
            net_put(size==1024?STX:SOH);net_put(seq);net_put(~seq);
            for(i=0;i<size;i++)net_put(buf[i]);
            if(crc_mode){net_put(crc>>8);net_put(crc);}else net_put(sum);
            c=read_byte();if(c==ACK)break;if(c==CAN||c==-2)goto done;
        }
        if(retry==10)goto done;seq++;sent+=count;progress(sent);
    }
    for(retry=0;retry<10;retry++){net_put(EOT);c=read_byte();if(c==ACK){ok=1;break;}if(c==CAN||c==-2)break;}
done:
    esx_f_close(fd);if(!ok)cancel();return ok;
}
int xmodem_receive(const char *name,int start_remote){
    uint8_t fd=open_write(name),seq=1,sum,crc_mode=1,started=0,retries=0,ok=0,raw=0;unsigned size,i,crc,check;int c,a,b;
    uint32_t received=0;
    if(fd==BAD){ansi_text("Cannot create file.\r\n");return 0;}
    uart_rx_error=0;
    net_binary();net_flush();progress(0);
    if(start_remote){net_put(13);net_flush();}
    while(retries<10){
        if(!started){
            ansi_text(crc_mode?"\rWaiting (CRC) ":"\rWaiting (checksum) ");
            if(retries==9)ansi_text("10");else ansi_feed('1'+retries);
            ansi_text("/10  0 bytes\033[K");
            net_put(crc_mode?'C':NAK);
        }
        c=x_header(150);
        if(c==CAN||c==-2)break;
        if(c==EOT){ok=1;break;}
        if(c!=SOH&&c!=STX){
            retries++;if(!started&&retries>=4)crc_mode=0;
            if(started)net_put(NAK);continue;
        }
        size=c==SOH?128:1024;
        net_packet_raw(raw);
        if(c==STX)crc_mode=1;
        a=net_wait(150);if(a==-2)break;if(a<0){x_error("Header timeout",0,2);goto retry;}
        b=net_wait(150);if(b==-2)break;if(b<0){x_error("Header timeout",1,2);goto retry;}
        if(((a+b)&255)==255&&a==seq)started=1;
        crc=0;sum=0;
        for(i=0;i<size;i++){
            c=net_wait(150);if(c<0)break;buf[i]=c;crc=crc16(crc,c);sum+=c;
        }
        if(c==-2)break;
        if(i==size){
            started=1;
            c=net_wait(150);check=(unsigned)c;
            if(crc_mode&&c>=0){c=net_wait(150);check=(check<<8)|(uint8_t)c;}
            if(c==-2)break;
            if(c>=0&&((a+b)&255)==255&&check==(crc_mode?crc:sum)){
                if(a==seq){
                    if(esx_f_write(fd,buf,size)!=size){ansi_text("\r\nSD write failed.\r\n");break;}
                    net_packet_raw(0);seq++;net_put(ACK);received+=size;progress(received);retries=0;continue;
                }
                if(received&&a==(uint8_t)(seq-1)){net_packet_raw(0);net_put(ACK);retries=0;continue;}
            }
            if(c<0)x_error("Missing check",i,size);
            else if(((a+b)&255)!=255||a!=seq)x_error("Block header",a,b);
            else x_error("CRC/checksum",check,crc_mode?crc:sum);
        }else x_error("Short block",i,size);
retry:
        if(!x_purge())break;
        raw^=1;retries++;if(started)net_put(NAK);
    }
    net_packet_raw(0);
    if(!ok&&retries>=10&&received==0)ansi_text("\r\nNo XMODEM data received.\r\n");
    if(esx_f_close(fd))ok=0;
    if(ok){net_put(ACK);net_flush();}else{cancel();esx_f_unlink(name);}return ok;
}
/* ZMODEM terrain: fixed hex/binary headers and CRC-16/CRC-32 data packets. */
enum {ZRQINIT,ZRINIT,ZSINIT,ZACK,ZFILE,ZSKIP,ZNAK,ZABORT,ZFIN,ZRPOS,ZDATA,ZEOF,ZFERR,ZCRC,ZCHALLENGE,ZCOMPL,ZCAN,ZFREECNT,ZCOMMAND,ZSTDERR};
#define ZDLE 24
#define ZCRCE 'h'
#define ZCRCG 'i'
#define ZCRCQ 'j'
#define ZCRCW 'k'
static uint8_t z32;
static uint32_t zpos;
static uint8_t zh[5];
static uint16_t zsize;
static void zescape(uint8_t c) NEXT_FASTCALL {
    if(c==0x7f){net_put(ZDLE);net_put('l');}
    else if(c==0xff){net_put(ZDLE);net_put('m');}
    else if((c&0x60)==0){net_put(ZDLE);net_put(c^0x40);}
    else net_put(c);
}
static int zbyte(void){
    int c,n,i;
    for(;;){
        c=read_byte();if(c<0)return c;
        if(c==0x11||c==0x13||c==0x91||c==0x93)continue;
        if(c!=ZDLE)return c;
        n=read_byte();if(n<0)return n;
        if(n==ZDLE){for(i=0;i<3;i++){n=read_byte();if(n!=ZDLE)break;}return -2;}
        if(n>=ZCRCE&&n<=ZCRCW)return 0x100|n;
        if(n=='l')return 0x7f;if(n=='m')return 0xff;
        if((n&0x60)==0x40)return n^0x40;
        if(n==0x11||n==0x13||n==0x91||n==0x93)continue;
        return -1;
    }
}
static void hex_send(uint8_t c) NEXT_FASTCALL {
    static const char digits[]="0123456789abcdef";
    net_put(digits[c>>4]);net_put(digits[c&15]);
}
static int hex_nibble(void){
    int c=read_byte();if(c<0)return c;c&=127;
    if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;
    if(c>='A'&&c<='F')return c-'A'+10;return -1;
}
static int hex_read(void){
    int a=hex_nibble(),b=hex_nibble();if(a<0||b<0)return -1;return (a<<4)|b;
}
static void zheader(uint8_t type,uint32_t pos,int binary){
    uint8_t i,c;uint16_t crc=0;
    net_put('*');if(!binary)net_put('*');net_put(ZDLE);net_put(binary?'A':'B');
    for(i=0;i<5;i++){
        c=i?(uint8_t)pos:type;if(i)pos>>=8;
        crc=crc16(crc,c);if(binary)zescape(c);else hex_send(c);
    }
    if(binary){zescape(crc>>8);zescape(crc);}
    else{hex_send(crc>>8);hex_send(crc);net_put('\r');net_put(0x8a);if(type!=ZFIN&&type!=ZACK)net_put(0x11);}
}
static int zget_header(void){
    int c,n,fmt,i;unsigned tries=0;uint16_t crc=0;uint32_t crc3=0xffffffffUL,expected=0;
    do{
        c=read_byte();if(c<0)return c;
        if(c==CAN){if(++tries>=5)return -2;}else tries=0;
        if((c&127)!='*')continue;
        do{n=read_byte();if(n<0)return n;}while((n&127)=='*');
        if(n!=ZDLE)continue;
        fmt=read_byte();if(fmt<0)return fmt;
        if(fmt=='A'||fmt=='B'||fmt=='C')break;
    }while(1);
    z32=fmt=='C';
    for(i=0;i<5;i++){
        c=fmt=='B'?hex_read():zbyte();if(c<0||c>255)return -1;
        zh[i]=c;crc=crc16(crc,c);crc3=crc32(crc3,c);
    }
    for(i=0;i<(z32?4:2);i++){
        c=fmt=='B'?hex_read():zbyte();if(c<0||c>255)return -1;
        if(z32)expected|=(uint32_t)c<<(8*i);else expected=(expected<<8)|c;
    }
    if(fmt=='B'){
        /* Hex headers always end with CR LF (possibly parity marked). */
        c=read_byte();if(c<0)return c;
        if((c&127)==13){c=read_byte();if(c<0)return c;}
    }
    if(expected!=(z32?(crc3^0xffffffffUL):(uint32_t)crc))return -1;
    zpos=(uint32_t)zh[1]|((uint32_t)zh[2]<<8)|((uint32_t)zh[3]<<16)|((uint32_t)zh[4]<<24);
    return zh[0];
}
static void zdata_send(unsigned size,uint8_t end){
    unsigned i;uint16_t crc=0;
    for(i=0;i<size;i++){crc=crc16(crc,buf[i]);zescape(buf[i]);}
    net_put(ZDLE);net_put(end);crc=crc16(crc,end);zescape(crc>>8);zescape(crc);
    if(end==ZCRCW)net_put(0x11);
}
static int zdata_read(void){
    int c,marker,i;uint16_t crc=0;uint32_t crc3=0xffffffffUL,expected=0;
    zsize=0;
    for(;;){
        c=zbyte();if(c<0)return c;
        if(c>255){marker=c&255;break;}
        if(zsize==sizeof(buf))return -1;
        buf[zsize++]=c;crc=crc16(crc,c);crc3=crc32(crc3,c);
    }
    crc=crc16(crc,marker);crc3=crc32(crc3,marker);
    for(i=0;i<(z32?4:2);i++){
        c=zbyte();if(c<0||c>255)return -1;
        if(z32)expected|=(uint32_t)c<<(8*i);else expected=(expected<<8)|c;
    }
    if(expected!=(z32?(crc3^0xffffffffUL):(uint32_t)crc))return -1;
    return marker;
}
static void zrinit(void){zheader(ZRINIT,0x21000400UL,0);}
static int safe_name(const char *s) NEXT_FASTCALL {
    unsigned i=0;if(!*s||*s=='.')return 0;
    while(*s){if(*s<32||*s=='/'||*s==92||*s==':'||*s=='*'||*s=='?'||*s=='"'||*s=='<'||*s=='>'||*s=='|')return 0;s++;if(++i>63)return 0;}
    return 1;
}
/* Keep existing SD files intact. Retry a collision under a numbered name. */
static uint8_t z_open_unique(char *name) NEXT_FASTCALL {
    uint8_t fd=open_write(name),n;
    if(fd!=BAD||errno!=FILE_EXISTS)return fd;
    n=strlen(name);
    if(n>60)memmove(name+3,name+n-60,61);
    else memmove(name+3,name,n+1);
    name[0]='0';name[1]='1';name[2]='-';
    do{
        fd=open_write(name);
        if(fd!=BAD||errno!=FILE_EXISTS)return fd;
        if(++name[1]>'9'){name[1]='0';name[0]++;}
    }while(name[0]<='9');
    return BAD;
}
/* Metadata parsing is banked on the Next to leave room for the stack. */
uint32_t batch_done,batch_total,batch_files,z_filesize;
unsigned batch_completed;
void z_metadata_decode(const uint8_t *p) NEXT_FASTCALL;
#ifdef __SDCC
#include <intrinsic.h>
#endif
static void z_metadata(unsigned n) NEXT_FASTCALL {
    z_filesize=UNKNOWN_SIZE;
    if(n>=zsize)return;
    buf[zsize-1]=0;
#ifdef __SDCC
    uint8_t saved=reg_read(0x51);
    intrinsic_di();reg_write(0x51,20);
#endif
    z_metadata_decode(buf+n);
#ifdef __SDCC
    reg_write(0x51,saved);intrinsic_ei();
#endif
}
static void z_bar(uint32_t done,uint32_t total){
    uint8_t i,filled=0;
    ansi_feed('[');
    if(total!=UNKNOWN_SIZE){
        if(done>=total)filled=16;
        else filled=done/((total>>4)+1);
    }
    for(i=0;i<16;i++)ansi_feed(i<filled?219:176);
    ansi_text("] ");show_number(done);ansi_feed('/');
    if(total==UNKNOWN_SIZE)ansi_feed('?');else show_number(total);
    ansi_text(" B");
}
static void z_batch_line(uint32_t done) NEXT_FASTCALL {
    ansi_text("Batch ");z_bar(done,batch_total);
    ansi_text("  Files ");show_number(batch_completed);ansi_feed('/');
    if(batch_files==UNKNOWN_SIZE)ansi_feed('?');else show_number(batch_files);
    ansi_text("\033[K");
}
static void z_progress(uint32_t pos) NEXT_FASTCALL {
    uint32_t done=batch_done+pos;
    if(done<batch_done)done=UNKNOWN_SIZE;
    ansi_text("\033[A\rFile  ");z_bar(pos,z_filesize);ansi_text("\033[K\r\n");
    z_batch_line(done);
}
int zmodem_receive(void){
    int type,mark,retries=0;uint8_t fd=BAD;uint32_t pos=0;char name[64];unsigned n;uint16_t last_draw=0;
    batch_done=batch_completed=0;batch_total=batch_files=UNKNOWN_SIZE;
    name[0]=0;net_binary();progress(0);zrinit();
    while(retries<12){
        type=zget_header();
        if(type==-2||type==ZCAN||type==ZABORT)break;
        switch(type){
        case ZRQINIT:zrinit();break;
        case ZSINIT:
            mark=zdata_read();if(mark==ZCRCW)zheader(ZACK,0,0);else zheader(ZNAK,0,0);break;
        case ZFILE:
            mark=zdata_read();
            if(mark<0){zheader(ZNAK,0,0);retries++;break;}
            if(fd!=BAD){zheader(ZRPOS,pos,0);break;}
            n=0;while(n<zsize&&buf[n])n++;
            if(n>=zsize||n>=sizeof(name)){zheader(ZSKIP,0,0);break;}
            memcpy(name,buf,n+1);
            if(!safe_name(name)){zheader(ZSKIP,0,0);break;}
            fd=z_open_unique(name);pos=0;
            if(fd==BAD){zheader(ZSKIP,0,0);net_flush();ansi_text("Cannot create file.\r\n");break;}
            zheader(ZRPOS,pos,0);net_flush();
            z_metadata(n+1);
            ansi_text("\rFile: ");ansi_text(name);ansi_text("\033[K\r\n\r\n");
            z_progress(0);last_draw=ticks();retries=0;break;
        case ZDATA:
            if(fd==BAD||zpos!=pos){zheader(ZRPOS,pos,0);retries++;break;}
            do{
                mark=zdata_read();
                if(mark<0){if(mark==-2)goto fail;zheader(ZRPOS,pos,0);retries++;break;}
                if(z_filesize!=UNKNOWN_SIZE&&pos+zsize>z_filesize)goto fail;
                if(esx_f_write(fd,buf,zsize)!=zsize)goto fail;
                pos+=zsize;retries=0;
                if(mark==ZCRCW||mark==ZCRCQ)zheader(ZACK,pos,0);
                if((uint16_t)(ticks()-last_draw)>=10){net_flush();z_progress(pos);last_draw=ticks();}
            }while(mark==ZCRCG||mark==ZCRCQ);
            break;
        case ZEOF:
            if(fd!=BAD&&zpos==pos&&(z_filesize==UNKNOWN_SIZE||z_filesize==pos)){
                if(esx_f_close(fd)){fd=BAD;esx_f_unlink(name);goto fail;}
                fd=BAD;name[0]=0;zrinit();net_flush();batch_completed++;z_filesize=pos;z_progress(pos);
                if(pos>UNKNOWN_SIZE-batch_done)batch_done=UNKNOWN_SIZE;else batch_done+=pos;
                ansi_text("\r\n");
            }else if(fd!=BAD){zheader(ZRPOS,pos,0);retries++;}
            else zrinit();
            break;
        case ZFIN:
            if(fd!=BAD)goto fail;
            zheader(ZFIN,0,0);type=read_byte();if(type=='O')read_byte();
            return batch_completed!=0;
        case ZCHALLENGE:zheader(ZACK,zpos,0);break;
        case ZFREECNT:zheader(ZACK,0,0);break;
        case ZCOMMAND:zheader(ZABORT,0,0);goto fail;
        default:retries++;if(fd!=BAD)zheader(ZRPOS,pos,0);else zrinit();break;
        }
    }
fail:
    if(fd!=BAD){esx_f_close(fd);esx_f_unlink(name);}
    cancel();return 0;
}
int zmodem_send(const char *name){
    uint8_t fd=open_read(name);uint32_t pos=0,total;struct esx_stat st;int type=-1,retries=0,ok=0;unsigned n,size,block=1024;
    const char *base=name,*p=name;
    if(fd==BAD)return 0;
    while(*p){if(*p=='/'||*p==92||*p==':')base=p+1;p++;}
    if(!safe_name(base)||esx_f_fstat(fd,&st))goto done;
    total=st.size;net_binary();progress(0);
    net_text("rz\r");zheader(ZRQINIT,0,0);
    while(retries++<12){
        type=zget_header();if(type==-2||type==ZCAN||type==ZABORT)goto done;
        if(type==ZRINIT)break;zheader(ZRQINIT,0,0);
    }
    if(type!=ZRINIT)goto done;
    n=(uint16_t)zpos;if(n&&n<block)block=n;
    retries=0;
    do{
        char *meta;
        zheader(ZFILE,0x01000000UL,1);
        n=strlen(base)+1;memcpy(buf,base,n);
        meta=format_number((char*)buf+n,total,0);meta=format_text(meta," 0 0 0 1 ");format_number(meta,total,0);
        zdata_send(n+strlen((char*)buf+n)+1,ZCRCW);
        type=zget_header();
        if(type==ZSKIP||type==-2||type==ZABORT)goto done;
    }while(type!=ZRPOS&&++retries<10);
    if(type!=ZRPOS||zpos>total)goto done;pos=zpos;
    retries=0;
    while(retries<12){
        if(pos>total||esx_f_seek(fd,pos,ESX_SEEK_SET)!=pos)goto done;
        if(pos==total){
            zheader(ZEOF,pos,0);type=zget_header();
            if(type==ZRINIT){ok=1;break;}
        }else{
            size=total-pos<block?(unsigned)(total-pos):block;
            if(esx_f_read(fd,buf,size)!=size)goto done;
            zheader(ZDATA,pos,1);zdata_send(size,ZCRCW);type=zget_header();
            if(type==ZACK&&zpos==pos+size){pos+=size;progress(pos);retries=0;continue;}
        }
        if(type==-2||type==ZCAN||type==ZABORT||type==ZFERR)goto done;
        if(type==ZRPOS&&zpos<=total)pos=zpos;
        retries++;
    }
    if(ok){
        ok=0;
        for(retries=0;retries<8;retries++){
            zheader(ZFIN,0,0);type=zget_header();
            if(type==ZFIN){net_text("OO");ok=1;break;}
            if(type==-2)break;
        }
    }
done:
    esx_f_close(fd);if(!ok)cancel();return ok;
}
