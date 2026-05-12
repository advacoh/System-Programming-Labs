NASM = nasm
CC   = gcc

NASMFLAGS = -f elf32
CFLAGS    = -m32 -Wall -Wextra -fno-pie -no-pie

all: multi

multi: multi.o
	$(CC) $(CFLAGS) multi.o -o multi

multi.o: multi.s
	$(NASM) $(NASMFLAGS) multi.s -o multi.o

clean:
	rm -f *.o multi
