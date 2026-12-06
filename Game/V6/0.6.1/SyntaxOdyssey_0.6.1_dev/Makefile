# Syntax Odyssey 0.6.1 Dev - susunan folder datar (semua .c/.h satu folder)
CC      ?= gcc
CFLAGS  ?= -O2 -std=gnu99 -Wall
CORE    = action.c aksi_acak.c aksi_akar.c aksi_kantong.c aksi_karma.c aksi_kertas.c aksi_langkah.c aksi_lentera.c \
          aksi_pedang.c aksi_registry.c aksi_umum.c combat.c ending.c game.c jalur.c outcome.c player.c shop.c util.c \
          chronicle.c journal.c
GFXSRC  = $(CORE) main.c gfx_bridge.c render.c ui.c scene_ui.c battle_ui.c animation.c fx.c audio.c journal_ui.c
RAYLIB  ?= /usr/local
LIBS    ?= -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm -lpthread

all: console
console:            ; $(CC) $(CFLAGS) -o syntax_odyssey_console main.c $(CORE)
sim:                ; $(CC) $(CFLAGS) -DGFX -o sim sim.c $(CORE)
gfx:                ; $(CC) $(CFLAGS) -DGFX -I$(RAYLIB)/include -o SyntaxOdyssey $(GFXSRC) $(LIBS)
release:            ; $(CC) $(CFLAGS) -DGFX -I$(RAYLIB)/include -o SyntaxOdyssey $(GFXSRC) $(LIBS) -mwindows
test:               ; $(CC) $(CFLAGS) -I. -o tests/t061 tests/test_061.c $(CORE) && ./tests/t061
.PHONY: all console sim gfx release test
