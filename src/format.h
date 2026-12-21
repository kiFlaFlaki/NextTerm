#ifndef FORMAT_H
#define FORMAT_H
#include <stdint.h>
/* Return the terminating NUL for appending the next field. */
char *format_text(char *out,const char *text);
char *format_number(char *out,uint32_t value,uint8_t width);
char *format_time(char *out,uint32_t seconds);
#endif
