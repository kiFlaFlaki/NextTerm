#include "format.h"

char *format_text(char *out,const char *text){
    while((*out=*text++))out++;
    return out;
}
char *format_number(char *out,uint32_t value,uint8_t width){
    char digits[10];uint8_t n=0;
    do{digits[n++]=(char)('0'+value%10);value/=10;}while(value);
    while(n<width){*out++='0';width--;}
    while(n)*out++=digits[--n];
    *out=0;return out;
}
char *format_time(char *out,uint32_t seconds){
    out=format_number(out,seconds/3600,2);*out++=':';
    out=format_number(out,(seconds/60)%60,2);*out++=':';
    return format_number(out,seconds%60,2);
}
