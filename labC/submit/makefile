CC=gcc
CFLAGS=-Wall -g

all: mypipeline myshell looper

mypipeline: mypipeline.c
	$(CC) $(CFLAGS) -o mypipeline mypipeline.c

myshell: myshell.c LineParser.c
	$(CC) $(CFLAGS) -o myshell myshell.c LineParser.c

looper: looper.c
	$(CC) $(CFLAGS) -o looper looper.c

clean:
	rm -f mypipeline myshell looper *.o