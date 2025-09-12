CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c99
LIBS = -lcrypto

all: client server

client: client.c sham.h
	$(CC) $(CFLAGS) -o client client.c $(LIBS)

server: server.c sham.h  
	$(CC) $(CFLAGS) -o server server.c $(LIBS)

clean:
	rm -f client server *.o server_log.txt client_log.txt output_file received_file

test-files:
	head -c 10K </dev/urandom > input_10kb.txt
	head -c 1M </dev/urandom > input_1mb.txt

.PHONY: all clean test-files