#ifndef NETWORK_H
#define NETWORK_H
#include "platform.h"
int esp_join(const char *ssid,const char *password);
int esp_connect(const char *host,unsigned port,uint8_t telnet);
void esp_disconnect(void);
void net_direct_begin(void);
void net_direct_end(void);
void net_direct_input(uint8_t c);
const char *net_connected_site(void);
const char *net_encoding(void);
uint8_t net_is_connected(void);
uint8_t net_pending(void);
int net_get(void);
void net_flush(void);
void net_binary(void);
void net_resize(void);
void net_packet_raw(uint8_t on) NEXT_FASTCALL;
void net_put(uint8_t c) NEXT_FASTCALL;
void net_text(const char *s) NEXT_FASTCALL;
int net_wait(unsigned frames) NEXT_FASTCALL;
extern uint8_t connected;
#endif
