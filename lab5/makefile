# Compiler and Linker definitions
CC = gcc
AS = nasm
LD = ld

# Flags
# -m32 for 32-bit architecture
# -g for debugging information
CFLAGS = -m32 -g -Wall
# elf32 format for the assembly file
ASFLAGS = -f elf32
# m elf_i386 to ensure 32-bit linking
LDFLAGS = -m elf_i386

# Targets
all: loader

# The final executable linking
# Order matters: loader.o must come before the library and script flags
loader: loader.o start.o startup.o
	$(LD) $(LDFLAGS) -o loader loader.o start.o startup.o -L/usr/lib32 -lc -T linking_script -dynamic-linker /lib32/ld-linux.so.2

# Compile C source to object file
loader.o: loader.c
	$(CC) $(CFLAGS) -c loader.c -o loader.o 

# Assemble the start.s file to start.o
start.o: start.s
	$(AS) $(ASFLAGS) start.s -o start.o

# Assemble the startup.s file to startup.o
startup.o: startup.s
	$(AS) $(ASFLAGS) startup.s -o startup.o

# Clean build artifacts
clean:
	rm -f *.o loader