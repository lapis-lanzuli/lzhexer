CC = gcc
CFLAGS = -Wall -Wextra -Iinclude
DFLAGS = -D_POSIX_C_SOURCE=200809L -D_FILE_OFFSET_BITS=64
LDLIBS = -lm

SRC = src/main.c
OUT = lzhexer

all:
	$(CC) $(CFLAGS) $(DFLAGS) $(SRC) -o $(OUT) $(LDLIBS)

clean:
	rm -f $(OUT)
