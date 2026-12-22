#ifndef SCREENS_H
#define SCREENS_H
#include "platform.h"
#define MAX_ENTRIES 24
/* NTD1 disk layout. */
typedef struct {char name[25];char host[65];uint16_t port;uint8_t telnet;} Entry;
enum { BOOK_LIST, BOOK_ADD, BOOK_EDIT, BOOK_DELETE, BOOK_CONNECT };
void draw_session(uint8_t direct,uint8_t echo);
void draw_transfer(uint8_t choice) NEXT_FASTCALL;
void draw_directory(uint8_t view,const Entry *entries,uint8_t count);
#endif
