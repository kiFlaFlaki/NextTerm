#ifndef SCREENS_H
#define SCREENS_H
#include "platform.h"
#define MAX_ENTRIES 24
/* Keep the 93-byte record so all 24 fit before the UART buffer at 0x68c0.
   Bit 0 selects Telnet. NTD2 adds an encoding in bits 1..2, with zero
   preserving the NTD1 behavior of using the current menu selection. */
typedef struct {char name[25];char host[65];uint16_t port;uint8_t flags;} Entry;
#define ENTRY_TELNET(e) ((e)->flags&1)
#define ENTRY_ENCODING(e) ((e)->flags>>1)
void show_book_encoding(uint8_t choice) NEXT_FASTCALL;
enum { BOOK_LIST, BOOK_ADD, BOOK_EDIT, BOOK_DELETE, BOOK_CONNECT };
void draw_session(uint8_t direct,uint8_t echo);
void draw_transfer(uint8_t choice) NEXT_FASTCALL;
void draw_directory(uint8_t view,const Entry *entries,uint8_t count);
#endif
