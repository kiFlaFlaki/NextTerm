#ifndef ATASCII_H
#define ATASCII_H
#include "platform.h"
extern uint8_t at_normal,at_inverse;
enum { READ_KEY=512, ANSI_FONT, ATARI_FONT, CURSOR_OFF, CURSOR_ON, SUSPEND_KEYS, RESUME_KEYS, AT_KEY=1024 };
int bank_action(int action) NEXT_FASTCALL;
int bank_dispatch(int action) NEXT_FASTCALL;
#endif
