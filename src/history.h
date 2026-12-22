#ifndef HISTORY_H
#define HISTORY_H
#include "platform.h"
#define HISTORY_CAPACITY 524288UL
extern uint8_t history_base_page;
void history_char(uint8_t c) NEXT_FASTCALL;
void history_clear(void);
void history_recent(uint8_t *dst) NEXT_FASTCALL;
uint32_t history_size(void);
uint8_t history_viewing(void);
void history_begin(void);
void history_end(void);
uint8_t history_key(int key) NEXT_FASTCALL;
int history_save(const char *name) NEXT_FASTCALL;
#endif
