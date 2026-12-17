CC = gcc
CFLAGS = -Wall -Wextra -O2
LDLIBS = -lssl -lcrypto

all: tlscheck

tlscheck: tlscheck.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f tlscheck

.PHONY: all clean
