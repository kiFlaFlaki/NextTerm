#ifndef TRANSFER_H
#define TRANSFER_H
int xmodem_send(const char *name,int use_1k);
int xmodem_receive(const char *name,int start_remote);
int zmodem_send(const char *name);
int zmodem_receive(void);
#endif
