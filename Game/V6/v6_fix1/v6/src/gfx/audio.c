/* audio.c — musik loop per suasana (OGG, crossfade) dan efek suara (WAV). */
#include <stdio.h>
#include <string.h>
#include "gfx_ui.h"
#include "audio.h"

static const char *MUS_FILE[MUS_COUNT] = {"title", "village", "forest", "shop", "smith", "battle", "boss", "final", "victory", "defeat"};
static const char *SFX_FILE[SFX_COUNT] = {"ui_move", "ui_ok", "ui_back", "text", "slash", "hit", "hurt", "claw", "fire", "heal", "potion", "coin",
    "craft", "flee", "assess", "talk", "enemy_death", "player_death", "boss_death", "boss_intro", "boss_roar", "victory", "gameover",
    "blackhole_charge", "blackhole_hit", "phase", "step"};
/* volume relatif tiap SFX (menyeimbangkan loudness) */
static const float SFX_GAIN[SFX_COUNT] = {0.35f, 0.5f, 0.5f, 0.22f, 0.7f, 0.85f, 0.8f, 0.7f, 0.7f, 0.6f, 0.6f, 0.55f,
    0.7f, 0.6f, 0.5f, 0.5f, 0.8f, 0.8f, 1.0f, 0.9f, 0.9f, 0.8f, 0.8f, 0.9f, 1.0f, 0.9f, 0.4f};

static Sound  g_sfx[SFX_COUNT];
static Music  g_mus[MUS_COUNT];
static int    g_ready = 0, g_cur = MUS_NONE, g_want = MUS_NONE, g_muted = 0, g_vol = 7, g_duck = 0;
static float  g_fade = 0;
static unsigned g_seed = 777u;

static float arnd(void) { g_seed = g_seed * 1664525u + 1013904223u; return (float)((g_seed >> 8) & 0xFFFF) / 65535.0f; }   /* bukan rand(): RNG game tidak boleh tergeser */

static void apply_master(void) { SetMasterVolume(g_muted ? 0.0f : g_vol / 10.0f); }

void audio_init(void) {
    int i;
    InitAudioDevice();
    g_ready = IsAudioDeviceReady();
    if (!g_ready) { TraceLog(LOG_WARNING, "Perangkat audio tidak tersedia: game berjalan tanpa suara"); return; }
    for (i = 0; i < SFX_COUNT; i++) {
        const char *p = gfx_asset_path(TextFormat("audio/sfx/%s.wav", SFX_FILE[i]));
        memset(&g_sfx[i], 0, sizeof g_sfx[i]);
        if (FileExists(p)) g_sfx[i] = LoadSound(p);
    }
    for (i = 0; i < MUS_COUNT; i++) {
        const char *p = gfx_asset_path(TextFormat("audio/music/%s.ogg", MUS_FILE[i]));
        memset(&g_mus[i], 0, sizeof g_mus[i]);
        if (FileExists(p)) { g_mus[i] = LoadMusicStream(p); }
    }
    apply_master();
}

void audio_shutdown(void) {
    int i;
    if (!g_ready) return;
    for (i = 0; i < SFX_COUNT; i++) if (g_sfx[i].frameCount > 0) UnloadSound(g_sfx[i]);
    for (i = 0; i < MUS_COUNT; i++) if (g_mus[i].frameCount > 0) { StopMusicStream(g_mus[i]); UnloadMusicStream(g_mus[i]); }
    CloseAudioDevice();
    g_ready = 0;
}

void audio_music(int id) { if (g_ready) g_want = id; }

void audio_update(float dt) {
    if (!g_ready) return;
    if (g_want != g_cur) {                         /* fade-out lagu lama, lalu mulai yang baru */
        g_fade -= dt / 0.45f;
        if (g_fade <= 0) {
            g_fade = 0;
            if (g_cur >= 0 && g_mus[g_cur].frameCount > 0) StopMusicStream(g_mus[g_cur]);
            g_cur = g_want;
            if (g_cur >= 0 && g_mus[g_cur].frameCount > 0) PlayMusicStream(g_mus[g_cur]);
        }
    } else if (g_fade < 1) { g_fade += dt / 0.7f; if (g_fade > 1) g_fade = 1; }
    if (g_cur >= 0 && g_mus[g_cur].frameCount > 0) {
        SetMusicVolume(g_mus[g_cur], g_fade * 0.55f * (g_duck ? 0.35f : 1.0f));
        UpdateMusicStream(g_mus[g_cur]);
    }
}

void audio_sfx(int id) {
    if (!g_ready || id < 0 || id >= SFX_COUNT || g_sfx[id].frameCount == 0) return;
    SetSoundVolume(g_sfx[id], SFX_GAIN[id]);
    SetSoundPitch(g_sfx[id], id == SFX_TEXT || id == SFX_UI_MOVE || id == SFX_HIT || id == SFX_SLASH ? 0.92f + 0.16f * arnd() : 1.0f);
    PlaySound(g_sfx[id]);
}

void audio_duck(int on) { g_duck = on; }
void audio_toggle_mute(void) { g_muted = !g_muted; if (g_ready) apply_master(); }
void audio_volume_step(int dir) { g_vol += dir; if (g_vol < 0) g_vol = 0; if (g_vol > 10) g_vol = 10; if (g_ready) apply_master(); }
int  audio_muted(void) { return g_muted; }
int  audio_volume_pct(void) { return g_vol * 10; }
