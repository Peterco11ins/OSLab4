CC = gcc
CFLAGS = -Wall -Wextra -g
PORTDEF = -DPORT=9001

all: serv cli

serv: serv.c list.c list.h
	$(CC) $(CFLAGS) $(PORTDEF) serv.c list.c -o server

cli: cli.c
	$(CC) $(CFLAGS) $(PORTDEF) cli.c -o client

clean:
	rm -f server client *.o