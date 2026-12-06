/* render.c — jendela, render-texture 640x360 (pixel art), skala bilangan bulat, loop utama & jeda. */
#include <stdio.h>
#include <math.h>
#include "gfx_ui.h"
#include "audio.h"
#include "version.h"

static RenderTexture2D g_rt;

void render_init(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, GAME_TITLE);
    SetWindowMinSize(640, 360);
    SetExitKey(KEY_NULL);                 /* Esc dipakai untuk kembali/jeda, bukan keluar */
    SetTargetFPS(60);
    g_rt = LoadRenderTexture(VW, VH);
    SetTextureFilter(g_rt.texture, TEXTURE_FILTER_POINT);   /* nearest-neighbor: tidak blur */
}
void render_shutdown(void) { UnloadRenderTexture(g_rt); CloseWindow(); }

void render_begin(void) { BeginTextureMode(g_rt); ClearBackground(BLACK); }

void render_end(void) {
    float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
    float s = fminf(sw / VW, sh / VH), w, h;
    if (s >= 1.0f) s = floorf(s);         /* integer scaling bila memungkinkan; rasio 16:9 selalu dijaga */
    w = VW * s; h = VH * s;
    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(g_rt.texture, (Rectangle){0, 0, (float)VW, -(float)VH},
                   (Rectangle){floorf((sw - w) / 2), floorf((sh - h) / 2), w, h}, (Vector2){0, 0}, 0, WHITE);
    EndDrawing();
}

static void draw_toast(float t) {
    char buf[40];
    int w;
    if (t <= 0) return;
    snprintf(buf, sizeof buf, audio_muted() ? "Suara: MATI  (M)" : "Volume %d%%  (M: mute, -/+)", audio_volume_pct());
    w = ui_text_w(buf, ui_fs());
    ui_panel(VW - w - 20, 6, w + 14, 18);
    ui_text_shadow(buf, VW - w - 13, 10, ui_fs(), t > 0.3f ? C_GOLD : C_DIM);
}

static void draw_pause(int sel) {
    static const char *items[4] = {"Lanjutkan", "Jurnal Perjalanan", "Menu Utama", "Keluar ke Desktop"};
    int i;
    DrawRectangle(0, 0, VW, VH, Fade(BLACK, 0.6f));
    ui_panel(200, 100, 240, 144);
    ui_text_center("JEDA", VW / 2, 110, ui_fs() * 2, C_GOLD);
    for (i = 0; i < 4; i++) {
        ui_text_center(items[i], VW / 2, 146 + i * 20, ui_fs(), i == sel ? C_GOLD : C_TEXT);
        if (i == sel) ui_icon(ICO_ARROW, VW / 2 - ui_text_w(items[i], ui_fs()) / 2 - 20, 142 + i * 20);
    }
}

int gfx_run(void) {
    enum { S_TITLE, S_GAME } state = S_TITLE;
    int paused = 0, pauseSel = 0, quit = 0;
    float toastT = 0; int jPress = 0;
    static GfxView v;   /* besar: jangan di stack */

    render_init();
    art_load();
    ui_init();
    fx_init();
    audio_init();
    title_reset();

    while (!WindowShouldClose() && !quit) {
        float dt = GetFrameTime();
        Input in = ui_poll_input(), none = {0, 0, 0, 0, 0, 0};
        if (dt > 0.05f) dt = 0.05f;                  /* animasi tidak meloncat saat lag */
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
        jPress = IsKeyPressed(KEY_J);                      /* dibaca SEKALI per frame */
        if (state == S_GAME && !paused) { if (jPress && !journal_ui_active()) { journal_ui_open(); jPress = 0; } }
        if (IsKeyPressed(KEY_M)) { audio_toggle_mute(); toastT = 1.6f; }
        if (IsKeyPressed(KEY_MINUS)) { audio_volume_step(-1); toastT = 1.6f; }
        if (IsKeyPressed(KEY_EQUAL)) { audio_volume_step(+1); toastT = 1.6f; }
        if (toastT > 0) toastT -= dt;
        audio_duck(paused);
        audio_update(dt);

        if (state == S_TITLE) {
            int a = title_update(&in, dt);
            if (a == 1) { game_ui_reset(); if (gfxb_start()) { state = S_GAME; paused = 0; } }
            else if (a == 2) quit = 1;
            render_begin(); title_draw(); draw_toast(toastT); render_end();
        } else {
            gfxb_snapshot(&v);
            if (paused) {
                if (in.up)   pauseSel = (pauseSel + 3) % 4;
                if (in.down) pauseSel = (pauseSel + 1) % 4;
                if (in.back) paused = 0;
                else if (in.ok) {
                    if (pauseSel == 0) paused = 0;
                    else if (pauseSel == 1) { paused = 0; journal_ui_open(); }
                    else if (pauseSel == 2) { gfxb_abort(); state = S_TITLE; paused = 0; title_reset(); }
                    else quit = 1;
                }
            } else if (journal_ui_active()) {
                paused = 0;                        /* jurnal: input hanya untuk penampil */
            } else if (in.back && !game_ui_cancel_option(&v)) { paused = 1; pauseSel = 0; in = none; }
            if (state == S_GAME) {
                if (journal_ui_active()) {
                    if (jPress) journal_ui_close(); else journal_ui_update(&in);
                    in = none;
                }
                game_ui_update(&v, (paused || journal_ui_active()) ? &none : &in, dt, paused || journal_ui_active());
                render_begin(); game_ui_draw(&v); if (paused) draw_pause(pauseSel); if (journal_ui_active()) journal_ui_draw(); draw_toast(toastT); render_end();
                if (v.finished && !v.promptKind && !battle_ui_busy()) { gfxb_abort(); state = S_TITLE; title_reset(); }
            } else { render_begin(); title_draw(); draw_toast(toastT); render_end(); }
        }
    }
    gfxb_abort();            /* hentikan thread game dengan aman */
    audio_shutdown();
    art_unload();            /* semua tekstur dilepas tepat sekali */
    ui_shutdown();
    render_shutdown();
    return 0;
}
