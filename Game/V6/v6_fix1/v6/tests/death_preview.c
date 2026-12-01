/* Pratinjau animasi kematian semua aktor memakai animation.c asli + stub raylib. */
#include <stdio.h>
#include <stdlib.h>
#include "gfx_ui.h"
int main(void) {
    int spr = SPR_DUSKIT, f; Actor a; RenderTexture2D rt;
    const char *s = getenv("KP_SPR"); if (s) spr = atoi(s);
    InitWindow(1280, 720, "t"); rt = LoadRenderTexture(VW, VH); art_load();
    actor_init(&a, spr, 320, 214, 1); actor_start_death(&a, 1.9f);
    for (f = 0; f < 130; f++) {
        BeginTextureMode(rt); draw_bg(BG_B_VOID); actor_update(&a, 1.0f / 60); actor_draw(&a); EndTextureMode();
        BeginDrawing(); EndDrawing();
    }
    art_unload(); CloseWindow(); return 0;
}
