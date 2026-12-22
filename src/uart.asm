; Buffered ESP RX for ZX Spectrum Next, SDCC/IX ABI.
; 1 MB: pages 24..31 (64 KiB); 2 MB: pages 160..223 (512 KiB).
; The ROM slot is restored before returning to C or enabling interrupts.
SECTION code_user
PUBLIC _uart_get, _uart_pump, _uart_reset_rx, _video_repeat_pair

PUBLIC _reg_read, _reg_write_packed

; Fastcall register access. H is the register and L is the value for writes.
_reg_write_packed:
    ld bc,$243b
    out (c),h
    inc b
    out (c),l
    ret

_reg_read:
    ld bc,$243b
    out (c),l
    inc b
    in l,(c)
    ret

_uart_reset_rx:
    ld hl,$2000
    ld (rx_head),hl
    ld (rx_tail),hl
    xor a
    ld (rx_head_page),a
    ld (rx_tail_page),a
    ld (_uart_rx_error),a
    ret

_uart_pump:
    ld bc,$133b
    in a,(c)
    bit 0,a
    ret z
    xor a
    jr rx_run

_uart_get:
    ld hl,(rx_head)
    ld de,(rx_tail)
    or a
    sbc hl,de
    jr nz,rx_get_buffered
    ld a,(rx_head_page)
    ld hl,rx_tail_page
    cp (hl)
    jr nz,rx_get_buffered
    ld bc,$133b
    in a,(c)
    bit 0,a
    jr z,rx_empty_fast
rx_get_buffered:
    ld a,1
    jr rx_run
rx_empty_fast:
    ld hl,-1
    ret

; Map the logical ring page to the RAM range selected at startup.
rx_map_page:
    push bc
    ld c,a
    ld a,(_uart_page_mask)
    cp 7
    ld a,c
    pop bc
    jr nz,rx_map_expanded
    add a,24
    jr rx_map
rx_map_expanded:
    add a,160
rx_map:
    nextreg $51,a
    ret

rx_run:
    ld (rx_pop),a
    ld a,i
    di
    push af
    ld bc,$243b
    ld a,$51
    out (c),a
    inc b
    in a,(c)
    push af
    call rx_fill

    ld a,(rx_pop)
    or a
    jr z,rx_done
    ld hl,(rx_tail)
    ld de,(rx_head)
    ld a,l
    cp e
    jr nz,rx_read
    ld a,h
    cp d
    jr nz,rx_read
    ld a,(rx_tail_page)
    ld de,rx_head_page
    ex de,hl
    cp (hl)
    ex de,hl
    jr z,rx_empty

rx_read:
    ld a,(rx_tail_page)
    call rx_map_page
    ld a,(hl)
    push af
    inc hl
    bit 6,h
    jr z,rx_read_done
    ld hl,$2000
    ld a,(rx_tail_page)
    inc a
    ld hl,_uart_page_mask
    and (hl)
    ld hl,$2000
    ld (rx_tail_page),a
rx_read_done:
    ld (rx_tail),hl
    pop af
    ld l,a
    ld h,0
    jr rx_done

rx_empty:
    ld hl,-1
rx_done:
    pop af
    nextreg $51,a
    pop af
    jp po,rx_return
    ei
rx_return:
    ret

; Fill from hardware FIFO without overwriting unread bytes.
rx_fill:
    ld a,(rx_head_page)
    call rx_map_page
    ld hl,(rx_head)
    ld de,(rx_tail)
    ld bc,$133b
rx_loop:
    in a,(c)
    bit 0,a
    jr z,rx_save
    and $64
    jr z,rx_space
    ld a,1
    ld (_uart_rx_error),a
rx_space:
    push hl
    inc hl
    res 6,h
    set 5,h
    ld a,l
    cp e
    jr nz,rx_store
    ld a,h
    cp d
    jr nz,rx_store
    ; Pointers match only at the end of a full ring if pages also match.
    ld a,(rx_head_page)
    ld c,a
    ld a,h
    cp $20
    jr nz,rx_check_page
    ld a,l
    or a
    jr nz,rx_check_page
    inc c
    ld a,c
    push hl
    ld hl,_uart_page_mask
    and (hl)
    pop hl
    ld c,a
rx_check_page:
    ld a,(rx_tail_page)
    cp c
    ld c,$3b
    jr z,rx_full
rx_store:
    pop hl
    inc b
    in a,(c)
    dec b
    ld (hl),a
    inc hl
    bit 6,h
    jr z,rx_loop
    ld hl,$2000
    ld a,(rx_head_page)
    inc a
    push hl
    ld hl,_uart_page_mask
    and (hl)
    pop hl
    ld (rx_head_page),a
    call rx_map_page
    jr rx_loop
rx_full:
    pop hl
rx_save:
    ld (rx_head),hl
    ret

; Fill a tilemap with the first two bytes already stored at address.
; void video_repeat_pair(void *address, unsigned remaining_bytes);
_video_repeat_pair:
    push ix
    ld ix,0
    add ix,sp
    ld l,(ix+4)
    ld h,(ix+5)
    ld c,(ix+6)
    ld b,(ix+7)
    ld a,b
    or c
    jr z,repeat_done
    ld d,h
    ld e,l
    inc de
    inc de
    ldir
repeat_done:
    pop ix
    ret

SECTION bss_user
PUBLIC _uart_rx_error
rx_head:       defs 2
rx_tail:       defs 2
rx_head_page:  defs 1
rx_tail_page:  defs 1
rx_pop:        defs 1
_uart_rx_error: defs 1

SECTION data_user
PUBLIC _uart_page_mask
_uart_page_mask: defb 7

