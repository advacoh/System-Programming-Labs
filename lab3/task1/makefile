NASM = nasm
GCC  = gcc
LD   = ld

NASMFLAGS = -f elf32
CFLAGS    = -m32 -Wall -ansi -c -nostdlib -fno-stack-protector
LDFLAGS   = -m elf_i386

all: task1

task1: start.o util.o
	$(LD) $(LDFLAGS) start.o util.o -o task1

start.o: start.s
	$(NASM) $(NASMFLAGS) start.s -o start.o

util.o: util.c util.h
	$(GCC) $(CFLAGS) util.c -o util.o

clean:
	rm -f *.o task1

.PHONY: all clean
