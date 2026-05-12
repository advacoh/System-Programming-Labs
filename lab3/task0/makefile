# ===========================
# Makefile for Lab3 - Tasks 0A, 0B, 0C
# ===========================

NASM = nasm
GCC  = gcc
LD   = ld

NASMFLAGS = -f elf32
CFLAGS    = -m32 -Wall -ansi -c -nostdlib -fno-stack-protector
LDFLAGS   = -m elf_i386

# ---- Default build ----
all: task0 task0b task0c

# ---- Task 0A ----
task0: start.o main.o util.o
	$(LD) $(LDFLAGS) start.o main.o util.o -o task0

start.o: start.s
	$(NASM) $(NASMFLAGS) start.s -o start.o

main.o: main.c util.h
	$(GCC) $(CFLAGS) main.c -o main.o

util.o: util.c util.h
	$(GCC) $(CFLAGS) util.c -o util.o


# ---- Task 0B ----
task0b: task0b.o
	$(LD) $(LDFLAGS) task0b.o -o task0b

task0b.o: task0b.s
	$(NASM) $(NASMFLAGS) task0b.s -o task0b.o


# ---- Task 0C (encoder in C using system_call) ----
task0c: start.o util.o task0c.o
	$(LD) $(LDFLAGS) start.o util.o task0c.o -o task0c

task0c.o: task0c.c util.h
	$(GCC) $(CFLAGS) task0c.c -o task0c.o


# ---- Clean all ----
clean:
	rm -f *.o task0 task0b task0c

.PHONY: all clean
