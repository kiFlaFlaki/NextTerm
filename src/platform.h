#ifndef PLATFORM_H
#define PLATFORM_H
#include <stdint.h>
#include <stddef.h>
#ifdef __SDCC
#define NEXT_FASTCALL __z88dk_fastcall
#else
#define NEXT_FASTCALL
#endif
#define COLS 80
#define ROWS 30
#define SCREEN_ROWS 32
#define BAR_INK 0x1ff
#define BAR_PAPER 0x013
#define KEY_MENU 256
#define KEY_UP 257
#define KEY_DOWN 258
#define KEY_LEFT 259
#define KEY_RIGHT 260
#define KEY_DELETE 261
#define KEY_BREAK 262
#define KEY_HOME 263
#define KEY_END 264
#define KEY_PAGE_UP 265
#define KEY_PAGE_DOWN 266
#define KEY_BBS_PAGE_UP 267
#define KEY_BBS_PAGE_DOWN 268
void hardware_init(void);
extern uint8_t bell_enabled;
void terminal_bell(void);
#ifdef __SDCC
void reg_write_packed(uint16_t pair) NEXT_FASTCALL;
#define reg_write(reg,value) reg_write_packed(((uint16_t)(reg)<<8)|(uint8_t)(value))
#else
void reg_write(uint8_t reg,uint8_t value);
#endif
uint8_t reg_read(uint8_t reg) NEXT_FASTCALL;
uint16_t ticks(void);
void delay_frames(unsigned n);
int key_poll(void);
extern uint8_t waiting_for_menu_key;
void wait_for_menu_key(void);
int uart_get(void);
void uart_pump(void);
void uart_reset_rx(void);
extern volatile uint8_t uart_rx_error;
void uart_put(uint8_t value) NEXT_FASTCALL;
void uart_text(const char *s) NEXT_FASTCALL;
void video_init(void);
void video_page(uint8_t page) NEXT_FASTCALL;
void video_view_begin(void);
void video_view_end(void);
void video_view_line(uint8_t row,const char *text);
void video_status_line(const char *text) NEXT_FASTCALL;
void status_update(void);
void video_backup(uint8_t restore) NEXT_FASTCALL;
void video_blink(uint8_t on) NEXT_FASTCALL;
void video_fill(unsigned pos,unsigned count,uint8_t ch,uint8_t attr);
void video_move(unsigned dst,unsigned src,unsigned count);
void video_cell(unsigned pos,uint8_t ch,uint8_t attr);
uint8_t video_attr(uint16_t fg,uint16_t bg,uint8_t underline);
void video_cursor(unsigned pos,uint8_t show);
#endif
