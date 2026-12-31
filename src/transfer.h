#ifndef TRANSFER_H
#define TRANSFER_H
#include <stdint.h>
extern uint8_t transfer_mode; /* Menu key '1' through '6'. */
int xmodem_send(const char *name,int use_1k);
int xmodem_receive(const char *name,int start_remote);
int zmodem_send(const char *name);
int zmodem_receive(void);
#endif
