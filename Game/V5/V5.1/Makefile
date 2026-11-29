# Kisah di Tanah Perbatasan V5
# Windows (MinGW):  make        -> kisah.exe (jendela buku)
# Semua platform:   make konsol -> konsol (versi teks, mesin yang sama)
#                   make sim    -> sim (bot uji tanpa layar)
CC ?= gcc
CFLAGS = -O2 -Wall -Wextra -std=gnu99
CORE = game.c ending.c jalur.c journal.c outcome.c player.c util.c \
       aksi_registry.c aksi_umum.c aksi_pedang.c aksi_akar.c aksi_kertas.c \
       aksi_kantong.c aksi_langkah.c aksi_lentera.c aksi_acak.c

kisah.exe: book.c $(CORE)
	$(CC) $(CFLAGS) book.c $(CORE) -o kisah.exe -lgdi32 -mwindows
konsol: konsol.c $(CORE)
	$(CC) $(CFLAGS) konsol.c $(CORE) -o konsol
sim: sim.c $(CORE)
	$(CC) $(CFLAGS) sim.c $(CORE) -o sim
.PHONY: clean
clean:
	rm -f kisah.exe konsol sim
