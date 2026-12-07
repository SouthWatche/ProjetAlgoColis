CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror

all: entrepot.exe

entrepot.exe: $(wildcard *.c) $(wildcard *.h)
	$(CC) $(CFLAGS) *.c -o entrepot.exe

clean:
	rm -f entrepot.exe

.PHONY: all clean
