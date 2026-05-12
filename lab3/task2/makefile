# Toolchain
CC    = gcc
NASM  = nasm
LD    = ld

# Flags
CFLAGS  = -m32 -Wall -Wextra -nostdlib -fno-stack-protector -fno-builtin
LDFLAGS = -m elf_i386

# Files
OBJS = start.o main.o util.o

# Default target
all: virus

# Link (do NOT use gcc here)
virus: $(OBJS)
	$(LD) $(LDFLAGS) -o virus $(OBJS)

# Assemble NASM file (even though it is .s)
start.o: start.s
	$(NASM) -f elf32 start.s -o start.o

# Compile C files
main.o: main.c util.h
	$(CC) $(CFLAGS) -c main.c -o main.o

util.o: util.c util.h
	$(CC) $(CFLAGS) -c util.c -o util.o

# Clean
clean:
	rm -f *.o virus

.PHONY: all clean
