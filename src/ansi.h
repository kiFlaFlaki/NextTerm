#ifndef ANSI_H
#define ANSI_H
#include "platform.h"
void ansi_reset(void);
void ansi_feed(uint8_t c) NEXT_FASTCALL;
void ansi_receive(uint8_t c) NEXT_FASTCALL;
void ansi_text(const char *s) NEXT_FASTCALL;
void ansi_cursor(uint8_t visible) NEXT_FASTCALL;
void ansi_key(int k) NEXT_FASTCALL;
void ansi_clear(void);
void ansi_menu_enter(void);
void ansi_menu_exit(void);
#endif
