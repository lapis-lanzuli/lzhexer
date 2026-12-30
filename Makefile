CC = gcc
CFLAGS = -Wall -Wextra -Iinclude
LDLIBS = -lm

SRC = src/main.c
OUT = lzhexer

all:
	$(CC) $(CFLAGS) $(SRC) -o $(OUT) $(LDLIBS)

clean:
	rm -f $(OUT)

