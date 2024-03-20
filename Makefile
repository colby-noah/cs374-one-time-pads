CC=gcc
CFLAGS=--std=gnu99 -Wall

all: keygen

keygen: keygen.c
	$(CC) $(CFLAGS) -o keygen keygen.c

clean:
	rm -f keygen
