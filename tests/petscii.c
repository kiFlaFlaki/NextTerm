/* Host regression test: cc -std=c99 -Isrc tests/petscii.c -o /tmp/pet && /tmp/pet */
#include <assert.h>
#include <string.h>
#include "platform.h"
#include "petscii_font.h"
static uint8_t x,y,lower,cursor,at_normal,at_inverse;
static uint8_t tile[ROWS*COLS],attr[ROWS*COLS],last_text;
static unsigned bells;
static void play_bell(void){bells++;}
static void history_char(uint8_t c){last_text=c;}
static void font_setup(uint8_t wide){assert(wide);}
static void intrinsic_di(void){}
static void intrinsic_ei(void){}
uint8_t reg_read(uint8_t r){(void)r;return 0;}
void reg_write(uint8_t r,uint8_t v){(void)r;(void)v;}
static uint8_t bank_color(uint16_t fg,uint16_t bg){
    assert(fg==0||bg==0);
    return fg?2:bg?4:0;
}
void video_cell(unsigned p,uint8_t c,uint8_t a){
    assert(p>=2*COLS&&p<27*COLS);
    tile[p]=c;attr[p]=a;
}
void video_move(unsigned d,unsigned s,unsigned n){
    assert(d>=2*COLS&&s>=2*COLS&&d+n<=27*COLS&&s+n<=27*COLS);
    memmove(tile+d,tile+s,n);memmove(attr+d,attr+s,n);
}
void video_fill(unsigned p,unsigned n,uint8_t c,uint8_t a){
    while(n--)video_cell(p++,c,a);
}
#include "petscii.h"
int main(void){
    unsigned i;
    pet_init();
    assert(PET_PAPER==0&&pet_colors[6]==0x04c);
    for(i=0;i<16;i++){
        pet_receive(pet_controls[i]);
        assert(at_normal==(i?2:0)&&at_inverse==(i?4:0));
    }
    /* Blue reverse labels and ordinary blue text must both be visible. */
    pet_receive(31);pet_receive(18);pet_receive('2');pet_receive(146);pet_receive('I');
    assert(attr[PET_TOP]==(4|1)&&attr[PET_TOP+2]==(2|1));
    pet_clear();
    for(i=0;i<256;i++){
        unsigned sc=pet_glyph(i&127,i>>7);
        assert(sc<128||sc-128<sizeof(pet_shapes)/8);
        if(sc>=128)assert(pet_bitmap(sc)==pet_shapes[sc-128]);
        pet_receive(i);
    }
    pet_receive(142);pet_receive(147);pet_receive(5);
    pet_receive('A');assert(tile[PET_TOP]==1&&last_text=='A');
    pet_receive(14);pet_receive('A');assert(lower&&last_text=='a');
    pet_receive(193);assert(last_text=='A');
    pet_receive(142);pet_receive(193);assert(tile[PET_TOP+6]==65);
    pet_receive(255);assert(tile[PET_TOP+8]==94);
    pet_receive(18);pet_receive(32);assert(attr[PET_TOP+10]==at_inverse);
    pet_receive(13);assert(!pet_reverse&&x==0&&y==1);
    pet_receive(19);pet_receive(148);assert(tile[PET_TOP+2]==1);
    pet_receive(29);pet_receive(20);assert(!x&&tile[PET_TOP]==1);
    pet_receive(7);assert(bells==2);
    for(i=0;i<1100;i++)pet_receive('A');
    assert(y==24&&x==20&&tile[PET_LAST]==1);
    assert(pet_key('a')==65&&pet_key('A')==193&&pet_key(8)==20&&pet_key(13)==13);
    assert(pet_key(KEY_UP)==145&&pet_key(KEY_DOWN)==17);
    assert(pet_key(KEY_LEFT)==157&&pet_key(KEY_RIGHT)==29);
    assert(pet_key(301)==176&&pet_key(359)==18&&pet_key(350)==146);
    for(i=0;i<8;i++)assert(pet_key(351+i)==pet_controls[i]);
    assert(pet_key(340)==256&&pet_key(359)==14&&pet_key(350)==142);
    for(i=0;i<8;i++)assert(pet_key(351+i)==pet_controls[8+i]);
}
