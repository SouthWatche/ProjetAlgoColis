CC = gcc
CFLAGS = -Wall -Wextra -Werror
SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.o)

all: entrepot generateur

entrepot: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) -lm

generateur: generateur.c
	$(CC) $(CFLAGS) -o $@ generateur.c

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f src/*.o entrepot generateur