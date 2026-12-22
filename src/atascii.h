#ifndef ATASCII_H
#define ATASCII_H
#include "platform.h"
extern uint8_t at_normal,at_inverse;
enum { ANSI_MODE, ATASCII_MODE, PETSCII_MODE };
extern uint8_t encoding_mode;
uint8_t bank_color(uint16_t fg,uint16_t bg);
enum { READ_KEY=512, ANSI_FONT, ATARI_FONT, PET_FONT, BELL, CURSOR_OFF, CURSOR_ON, SUSPEND_KEYS, RESUME_KEYS, MAIN_MENU, AT_KEY=1024 };
int bank_action(int action) NEXT_FASTCALL;
void draw_main_menu(void);
int bank_dispatch(int action) NEXT_FASTCALL;
#endif
