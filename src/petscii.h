/* Included in the PAGE_21 translation unit to share the wide font, cursor
   coordinates, AY bell and MMU-safe tilemap helpers with ATASCII. */
enum { PET_TOP=2*COLS, PET_LAST=PET_TOP+24*COLS };
static uint8_t pet_reverse,pet_saved[4],pet_alt;
static const uint8_t pet_controls[16]={
    144,5,28,159,156,30,31,158,129,149,150,151,152,153,154,155
};
/* Keep the C64 blue background separate from the 16 selectable inks.
   Blue ($1F) must remain visible for both text and reversed menu labels. */
enum { PET_PAPER=0x04c };
static const uint16_t pet_colors[16]={
    0,511,0x109,0x0ee,0x14c,0x06a,0x12f,0x1ba,
    0x151,0x0c8,0x19b,0x092,0x0db,0x135,0x0df,0x16d
};
static void pet_ink(uint8_t index){
    uint16_t ink=pet_colors[index],paper=PET_PAPER;
    at_normal=bank_color(ink,paper);
    at_inverse=bank_color(paper,ink);
}
static unsigned pet_pos(void){return PET_TOP+y*COLS+x*2;}
static void pet_cursor(uint8_t on){
    uint8_t saved,*p;
    if(cursor==on)return;
    saved=reg_read(0x52);
    p=(uint8_t*)0x4000+pet_pos()*2;
    intrinsic_di();reg_write(0x52,14);
    if(on){
        memcpy(pet_saved,p,4);
        p[0]=p[2]=32;p[1]=p[3]=at_inverse;
    }else memcpy(p,pet_saved,4);
    reg_write(0x52,saved);intrinsic_ei();cursor=on;
}
static void pet_clear(void){
    x=y=pet_reverse=0;
    video_fill(PET_TOP,25*COLS,32,at_normal);
}
static void pet_init(void){
    pet_alt=0;pet_ink(14);pet_clear();
}
static void pet_down(void){
    if(y<24)y++;
    else{
        video_move(PET_TOP,PET_TOP+COLS,24*COLS);
        video_fill(PET_LAST,COLS,32,at_normal);
    }
}
static void pet_right(void){if(++x==40){x=0;pet_down();}}
static void pet_left(void){
    if(x)x--;
    else if(y){y--;x=39;}
}
static void pet_receive(uint8_t c){
    uint8_t i,sc,a;
    unsigned p,n;
    pet_cursor(0);
    if((c&127)<32){
        for(i=0;i<16;i++)if(c==pet_controls[i]){pet_ink(i);return;}
        switch(c){
        case 7:play_bell();break;
        case 13:case 141:x=pet_reverse=0;pet_down();history_char(10);break;
        case 14:case 142:
            if(lower!=(c==14)){lower=c==14;font_setup(1);}
            break;
        case 17:pet_down();break;
        case 145:if(y)y--;break;
        case 29:pet_right();break;
        case 157:pet_left();break;
        case 18:case 146:pet_reverse=c==18;break;
        case 19:x=y=0;break;
        case 147:pet_clear();history_char(12);break;
        case 20:case 148:
            if(c==20){if(!x&&!y)return;pet_left();history_char(8);}
            p=pet_pos();n=78-x*2;
            if(n){
                if(c==20)video_move(p,p+2,n);
                else video_move(p+2,p,n);
            }
            video_fill(c==20?p+n:p,2,32,at_normal);
            break;
        }
        return;
    }
    /* PETSCII to screen RAM. $FF is the pi alias, not $BF. */
    if(c==255)sc=94;
    else if(c>=192)sc=c-128;
    else if(c>=160)sc=c-64;
    else if(c>=96)sc=c-32;
    else if(c>=64)sc=c-64;
    else sc=c;
    p=pet_pos();a=pet_reverse?at_inverse:at_normal;
    if(sc==32)video_fill(p,2,32,a);
    else{
        video_cell(p,sc,a|1);video_cell(p+1,sc+128,a|1);
    }
    i=pet_glyph(sc,lower);
    history_char(i<128?i:sc==96?' ':sc==64?'-':sc==93?'|':'#');
    pet_right();
}
static int pet_key(int k){
    static const uint8_t arrows[]={145,17,157,29};
    static const uint8_t cbm[]={176,191,188,172,177,187,165,180,162,181,161,182,167,
                                170,185,175,171,178,174,163,184,190,179,189,183,173};
    if(k>=KEY_UP&&k<=KEY_RIGHT)return arrows[k-KEY_UP];
    if(k==8)return 20;
    if(k>='a'&&k<='z')return k-32;
    if(k>='A'&&k<='Z')return k+128;
    if(k>=301&&k<=326)return cbm[k-301];
    if(k==340){pet_alt^=8;return 256;}
    if(k==350)return pet_alt?142:146;
    if(k==359)return pet_alt?14:18;
    if(k>=351&&k<=358)return pet_controls[pet_alt+k-351];
    if(k>=96&&k<128)return k+96;
    return k;
}
