#ifndef ANSI_H
#define ANSI_H
#include <stdint.h>
void ansi_reset(void);
void ansi_feed(uint8_t c);
void ansi_receive(uint8_t c);
void ansi_text(const char *s);
void ansi_cursor(uint8_t visible);
void ansi_key(int k);
void ansi_clear(void);
void ansi_menu_enter(void);
void ansi_menu_exit(void);
#endif
