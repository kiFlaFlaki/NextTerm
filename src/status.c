#include "platform.h"
#include "network.h"
#include "history.h"
#include "transfer.h"
#include <arch/zxn/esxdos.h>
#include "format.h"
#include <time.h>
#include <string.h>

#ifdef __SDCC
/* Unused bank 5 memory in the MMU3 slot; safe during tilemap writes. */
static __at (0x6f80) char status_text[81];
#else
static char status_text[81];
#endif
static const char *last_encoding;
static const char *const modes[]={
    "1 XMODEM DL","2 XMODEM 128 UP","3 XMODEM 1K UP",
    "ZMODEM","5 ZMODEM UP","6 XMODEM DL+CR"
};
static uint8_t last_mode;
static uint16_t last_frame;
static uint32_t elapsed,wall;
static uint8_t initialized,was_connected,clock_valid,was_viewing,was_bell;
void status_update(void){
    uint16_t now=ticks(),delta=now-last_frame;
    uint8_t online=net_is_connected(),view=waiting_for_menu_key?2:history_viewing();
    const char *encoding=net_encoding();
    uint8_t refresh=view!=was_viewing||encoding!=last_encoding||bell_enabled!=was_bell||transfer_mode!=last_mode;
    uint8_t hz,changed,valid;
    uint16_t seconds;
    uint32_t new_wall,clock_delta;
    struct dos_tm dt;
    if(initialized&&online==was_connected&&!refresh&&delta<50)return;
    hz=(reg_read(5)&4)?60:50;
    changed=(!initialized||online!=was_connected);
    if(!changed&&!refresh&&delta<hz)return;
    seconds=delta/hz;
    last_frame+=seconds*hz;
    uart_pump();valid=(esx_m_getdate(&dt)==0);uart_pump();
    if(valid){
        new_wall=(uint32_t)(dt.time>>11)*3600+(uint16_t)((dt.time>>5)&63)*60+(dt.time&31)*2;
        /* DOS time stores pairs of seconds. Advance by video frames between
           RTC samples, and resync only when the clocks disagree. */
        if(clock_valid){
            wall+=seconds;
            if(wall>=86400UL)wall-=86400UL;
            clock_delta=(wall+86400UL-new_wall)%86400UL;
            if(clock_delta>2&&clock_delta<86399UL)wall=new_wall;
        }else wall=new_wall;
    }
    clock_valid=valid;
    if(changed){elapsed=0;last_frame=now;}
    else if(online)elapsed+=seconds;
    last_encoding=encoding;
    was_bell=bell_enabled;
    last_mode=transfer_mode;
    initialized=1;was_connected=online;was_viewing=view;
    {
        unsigned len,prefix,site_len=0,room;
        const char *site=net_connected_site();
        if(!*site)site="(unknown)";
        char *p=format_time(format_text(status_text," | "),elapsed);
        p=format_text(format_text(p," | "),encoding);
        p=format_text(format_text(p," | "),modes[transfer_mode-'1']);
        if(waiting_for_menu_key)format_text(p," | Any key for menu");
        else if(view)format_text(p," HISTORY");
        len=strlen(status_text);prefix=online?9:7;
        room=len+prefix+1<68?68-len-prefix-1:0;
        if(online){site_len=strlen(site);if(site_len>room)site_len=room;}
        if(site_len)prefix+=site_len+1;
        memmove(status_text+prefix,status_text,len);
        memcpy(status_text,online?"CONNECTED":"OFFLINE",online?9:7);
        if(site_len){
            status_text[9]=' ';memcpy(status_text+10,site,site_len);
            if(site[site_len])status_text[9+site_len]='~';
        }
        if(prefix+len<69)memset(status_text+prefix+len,' ',69-prefix-len);
        status_text[69]=bell_enabled?'B':' ';
        status_text[70]=status_text[71]=' ';
        if(clock_valid)format_time(status_text+72,wall);
        else strcpy(status_text+72,"--:--:--");
    }
    /* Status-only C/O glyphs have one pixel of left padding. */
    status_text[0]=online?1:2;
    video_status_line(status_text);
}
