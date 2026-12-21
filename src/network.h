#ifndef NETWORK_H
#define NETWORK_H
#include <stdint.h>
int esp_join(const char *ssid,const char *password);
int esp_connect(const char *host,unsigned port,uint8_t telnet);
void esp_disconnect(void);
void net_direct_begin(void);
void net_direct_end(void);
void net_direct_input(uint8_t c);
const char *net_connected_site(void);
uint8_t net_is_connected(void);
uint8_t net_pending(void);
int net_get(void);
void net_flush(void);
void net_binary(void);
void net_put(uint8_t c);
void net_text(const char *s);
int net_wait(unsigned frames);
extern uint8_t connected;
#endif
