CC ?= gcc
CFLAGS = -std=c99 -Wall -Wextra -O2
CORE = player.c outcome.c jalur.c util.c ending.c $(wildcard aksi_*.c) action.c combat.c shop.c game.c
UI = gfx_bridge.c animation.c audio.c battle_ui.c fx.c render.c scene_ui.c ui.c

console: $(CORE) main.c
	$(CC) $(CFLAGS) $^ -o kisah_console
# Bot uji tanpa layar: mesin yang sama persis dengan build grafis (-DGFX), tanpa raylib.
sim: $(CORE) sim.c
	$(CC) $(CFLAGS) -DGFX $^ -o sim
gfx: $(CORE) main.c $(UI)
	$(CC) $(CFLAGS) -DGFX $^ -o kisah_gfx -lraylib -lpthread -lm
clean:
	rm -f kisah_console sim kisah_gfx
