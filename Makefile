ZCC ?= zcc
CFLAGS = +zxn -clib=sdcc_iy -startup=31 -SO3 --opt-code-size --max-allocs-per-node10000 -pragma-define:CRT_ORG_CODE=32768 -pragma-define:CRT_ORG_PAGE_21=0x6000 -pragma-define:CRT_ORG_PAGE_20=0x2000 -pragma-define:CRT_ORG_PAGE_42=0x2000 -pragma-define:REGISTER_SP=65534 -pragma-define:CRT_ENABLE_STDIO=0 -pragma-define:CLIB_MALLOC_HEAP_SIZE=0 -pragma-define:CLIB_STDIO_HEAP_SIZE=0 -pragma-define:CRT_INITIALIZE_BSS=1 -pragma-define:CRT_INTERRUPT_MODE=1 -pragma-define:CRT_STACK_SIZE=1024
SRC = src/main.c src/screens.c src/menu.c src/atascii.c src/platform.c src/ansi.c src/transfer.c src/zmetadata.c src/network.c src/uart.asm src/font.asm src/history.c src/status.c src/format.c
all: NextTerm.nex
NextTerm.nex: $(SRC) src/screens.h src/atascii.h src/petscii.h src/petscii_font.h src/platform.h src/ansi.h src/transfer.h src/network.h src/font.h src/history.h src/format.h
	$(ZCC) $(CFLAGS) $(SRC) -o NextTerm -subtype=nex -create-app -m
clean:
	rm -f NextTerm NextTerm.nex NextTerm.bin NextTerm.map NextTerm_*.bin
.PHONY: all clean
