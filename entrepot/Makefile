CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -O2

SOURCES = $(wildcard src/*.c)
ENTETES = $(wildcard src/*.h)

all: entrepot.exe generateur.exe

# programme principal : a lancer depuis ce dossier (./entrepot.exe)
entrepot.exe: $(SOURCES) $(ENTETES)
	$(CC) $(CFLAGS) $(SOURCES) -o entrepot.exe

# generateur de scenarios (programme separe)
generateur.exe: generateur.c
	$(CC) $(CFLAGS) generateur.c -o generateur.exe

clean:
	rm -f entrepot.exe generateur.exe

.PHONY: all clean
