CC = gcc
CFLAGS = -m32 -Wall -Wextra -g -fno-pie -fno-stack-protector
TARGET = hexeditplus
SRC = task1.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET) *.o
