CC=gcc
CFLAGS=--std=gnu99 -Wall

all: keygen enc_client 

keygen: keygen.c
	$(CC) $(CFLAGS) -o keygen keygen.c
	
enc_client: enc_client.c
	$(CC) $(CFLAGS) -o enc_client enc_client.c

clean:
	rm -f keygen enc_client 
