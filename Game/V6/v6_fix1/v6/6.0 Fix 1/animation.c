/* animation.c — pemuatan aset (spritesheet, background, ikon, fx) dan animasi aktor. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "gfx_ui.h"

Sprite    g_spr[SPR_COUNT];
Texture2D g_bg[BG_COUNT];
FxSheet   g_fx[FX_COUNT];
Texture2D g_icons; int g_iconCount = 0;
Texture2D g_glow, g_clouds;
Light g_lights[BG_COUNT][MAX_LIGHTS]; int g_lightCount[BG_COUNT];

static const char *SPR_KEY[SPR_COUNT] = {"hero", "serigala", "bandit", "beruang", "pedagang", "alfa", "kepala", "naga", "duskit"};
static const char *BG_KEY[BG_COUNT]   = {"title", "village", "forest", "shop", "smith", "b_forest", "b_road", "b_cliff", "b_void", "end_bad", "end_good"};
static const char *FX_KEY[FX_COUNT]   = {"slash", "claw", "fire", "heal", "blackhole"};
/* nilai bawaan bila assets.cfg hilang; sprite tetap bisa diganti dengan mengubah cfg + PNG */
static const int DEF_DIM[SPR_COUNT][2] = {{80,71},{74,54},{72,70},{92,70},{54,70},{162,109},{180,130},{190,135},{150,150}};

static Texture2D load_or_placeholder(const char *rel, int w, int h, Color col) {
    Texture2D t = {0};
    const char *p = gfx_asset_path(rel);
    if (FileExists(p)) t = LoadTexture(p);
    if (t.id == 0) {   /* aset hilang: placeholder agar game tetap berjalan */
        Image im = GenImageColor(w, h, col);
        t = LoadTextureFromImage(im);
        UnloadImage(im);
        TraceLog(LOG_WARNING, "ASET HILANG: %s (placeholder dipakai)", rel);
    }
    SetTextureFilter(t, TEXTURE_FILTER_POINT);   /* pixel tajam, tanpa blur */
    return t;
}

void art_load(void) {
    char line[256], key[32], file[128];
    FILE *f = fopen(gfx_asset_path("assets.cfg"), "r");
    int i, got[SPR_COUNT] = {0};
    memset(g_spr, 0, sizeof g_spr); memset(g_fx, 0, sizeof g_fx);
    memset(g_lightCount, 0, sizeof g_lightCount);
    for (i = 0; i < SPR_COUNT; i++) { g_spr[i].fw = DEF_DIM[i][0]; g_spr[i].fh = DEF_DIM[i][1]; g_spr[i].idleFrames = 4; g_spr[i].idleFps = 5; g_spr[i].foot = 6; }
    for (i = 0; i < FX_COUNT; i++) { g_fx[i].fw = g_fx[i].fh = 64; g_fx[i].frames = 5; g_fx[i].fps = 14; }
    if (f) {
        while (fgets(line, sizeof line, f)) {
            int a, b, c, d, e, ft = 6, lr, lg, lb, lf, lx, ly, lrad;
            float fps;
            if (sscanf(line, "spr %31s %127s %d %d %d %f %d %d", key, file, &a, &b, &c, &fps, &d, &ft) >= 7) {
                for (i = 0; i < SPR_COUNT; i++) if (!strcmp(key, SPR_KEY[i])) {
                    g_spr[i].fw = a; g_spr[i].fh = b; g_spr[i].idleFrames = c; g_spr[i].idleFps = fps; g_spr[i].deathStyle = d; g_spr[i].foot = ft;
                    g_spr[i].tex = load_or_placeholder(file, a * 7, b, (Color){200, 0, 200, 255});
                    got[i] = 1;
                }
            } else if (sscanf(line, "fx %31s %127s %d %d %d %f", key, file, &a, &b, &c, &fps) == 6) {
                for (i = 0; i < FX_COUNT; i++) if (!strcmp(key, FX_KEY[i])) {
                    g_fx[i].fw = a; g_fx[i].fh = b; g_fx[i].frames = c; g_fx[i].fps = fps;
                    g_fx[i].tex = load_or_placeholder(file, a * c, b, (Color){255, 255, 255, 80});
                }
            } else if (sscanf(line, "bg %31s %127s", key, file) == 2) {
                for (i = 0; i < BG_COUNT; i++) if (!strcmp(key, BG_KEY[i])) g_bg[i] = load_or_placeholder(file, VW, VH, (Color){20, 14, 30, 255});
            } else if (sscanf(line, "light %31s %d %d %d %d %d %d %d", key, &lx, &ly, &lrad, &lr, &lg, &lb, &lf) == 8) {
                for (i = 0; i < BG_COUNT; i++) if (!strcmp(key, BG_KEY[i]) && g_lightCount[i] < MAX_LIGHTS) {
                    Light *L = &g_lights[i][g_lightCount[i]++];
                    L->x = lx; L->y = ly; L->r = lrad; L->flick = lf; L->c = (Color){(unsigned char)lr, (unsigned char)lg, (unsigned char)lb, 255};
                }
            } else if (sscanf(line, "tex %31s %127s", key, file) == 2) {
                if (!strcmp(key, "glow"))   g_glow = load_or_placeholder(file, 128, 128, (Color){255, 255, 255, 40});
                if (!strcmp(key, "clouds")) g_clouds = load_or_placeholder(file, 640, 140, (Color){255, 255, 255, 0});
            } else if (sscanf(line, "icons %127s %d %d", file, &e, &a) == 3) {
                g_icons = load_or_placeholder(file, 16 * a, 16, (Color){255, 0, 255, 255}); g_iconCount = a;
            }
        }
        fclose(f);
    } else TraceLog(LOG_WARNING, "assets/assets.cfg tidak ditemukan; memakai placeholder");
    for (i = 0; i < SPR_COUNT; i++) if (!got[i]) {
        g_spr[i].tex = load_or_placeholder(TextFormat("sprites/%s.png", SPR_KEY[i]), g_spr[i].fw * 7, g_spr[i].fh, (Color){200, 0, 200, 255});
    }
    for (i = 0; i < SPR_COUNT; i++) {
        g_spr[i].frames = g_spr[i].fw > 0 ? g_spr[i].tex.width / g_spr[i].fw : 1;
        if (g_spr[i].frames < 1) g_spr[i].frames = 1;
        if (g_spr[i].idleFrames > g_spr[i].frames) g_spr[i].idleFrames = g_spr[i].frames;
        g_spr[i].loaded = 1;
    }
    for (i = 0; i < BG_COUNT; i++) if (g_bg[i].id == 0) g_bg[i] = load_or_placeholder(TextFormat("backgrounds/%s.png", BG_KEY[i]), VW, VH, (Color){20, 14, 30, 255});
    for (i = 0; i < FX_COUNT; i++) if (g_fx[i].tex.id == 0) g_fx[i].tex = load_or_placeholder(TextFormat("fx/%s.png", FX_KEY[i]), 64 * 5, 64, (Color){255, 255, 255, 80});
    if (g_glow.id == 0)   g_glow = load_or_placeholder("fx/glow.png", 128, 128, (Color){255, 255, 255, 40});
    if (g_clouds.id == 0) g_clouds = load_or_placeholder("fx/clouds.png", 640, 140, (Color){255, 255, 255, 0});
    if (g_icons.id == 0) { g_icons = load_or_placeholder("ui/icons.png", 16 * 19, 16, (Color){255, 0, 255, 255}); g_iconCount = 19; }
}

void art_unload(void) {   /* semua tekstur dilepas tepat sekali */
    int i;
    for (i = 0; i < SPR_COUNT; i++) if (g_spr[i].tex.id) { UnloadTexture(g_spr[i].tex); g_spr[i].tex.id = 0; }
    for (i = 0; i < BG_COUNT; i++)  if (g_bg[i].id)      { UnloadTexture(g_bg[i]);      g_bg[i].id = 0; }
    for (i = 0; i < FX_COUNT; i++)  if (g_fx[i].tex.id)  { UnloadTexture(g_fx[i].tex);  g_fx[i].tex.id = 0; }
    if (g_icons.id) { UnloadTexture(g_icons); g_icons.id = 0; }
    if (g_glow.id) { UnloadTexture(g_glow); g_glow.id = 0; }
    if (g_clouds.id) { UnloadTexture(g_clouds); g_clouds.id = 0; }
}

int art_sprite_for(const char *n) {
    if (!strcmp(n, "Serigala Lapar"))    return SPR_SERIGALA;
    if (!strcmp(n, "Bandit Jalanan"))    return SPR_BANDIT;
    if (!strcmp(n, "Beruang Hutan"))     return SPR_BERUANG;
    if (!strcmp(n, "Pedagang Keliling")) return SPR_PEDAGANG;
    if (!strcmp(n, "Alfa Serigala"))     return SPR_ALFA;
    if (!strcmp(n, "Kepala Bandit"))     return SPR_KEPALA;
    if (!strcmp(n, "Naga Perbatasan"))   return SPR_NAGA;
    if (!strcmp(n, "Duskit the Fallen Knight")) return SPR_DUSKIT;
    return SPR_BANDIT;
}

void draw_bg(int bg) { DrawTexture(g_bg[bg], 0, 0, WHITE); }
void draw_bg_dim(int bg, float dim) { draw_bg(bg); if (dim > 0) DrawRectangle(0, 0, VW, VH, Fade(BLACK, dim)); }

/* ---------------- aktor ---------------- */
void actor_init(Actor *a, int spr, float x, float y, int flip) {
    memset(a, 0, sizeof *a);
    a->spr = spr; a->x = x; a->y = y; a->flip = flip; a->alpha = 1; a->st = ANIM_IDLE; a->flashCol = WHITE;
}
void actor_start_death(Actor *a, float dur) { a->st = ANIM_DEAD; a->dead = 1; a->deathT = 0; a->deathDur = dur > 0.1f ? dur : 0.1f; }
void actor_update(Actor *a, float dt) {
    a->t += dt;
    if (a->flash > 0) { a->flash -= dt * 3.5f; if (a->flash < 0) a->flash = 0; }
    if (a->st == ANIM_DEAD) { a->deathT += dt; if (a->deathT >= a->deathDur) a->deathT = a->deathDur; }
}

static int frame_for(const Actor *a) {
    const Sprite *s = &g_spr[a->spr]; int f;
    switch (a->st) {
        case ANIM_WINDUP: f = s->idleFrames; break;
        case ANIM_STRIKE: f = s->idleFrames + 1; break;
        case ANIM_HURT: case ANIM_DEAD: f = s->idleFrames + 2; break;
        default: f = (int)(a->t * s->idleFps) % (s->idleFrames > 0 ? s->idleFrames : 1); break;
    }
    return f >= s->frames ? s->frames - 1 : f;   /* tidak pernah keluar dari sheet */
}

void actor_draw_additive(const Actor *a, Color tint, float amount, int dx, int dy);

void actor_draw(const Actor *a) {
    const Sprite *s = &g_spr[a->spr];
    int fr = frame_for(a), fw = s->fw, fh = s->fh, style = s->deathStyle;
    float px = floorf(a->x + a->ox + 0.5f), py = floorf(a->y + a->oy + 0.5f);
    float sx = (float)(fr * fw), p = 0;
    Rectangle src = {sx, 0, (float)(a->flip ? -fw : fw), (float)fh};
    Vector2 org = {(float)(fw / 2), (float)(fh - s->foot)};
    if (a->st == ANIM_DEAD) {
        p = a->deathT / a->deathDur;
        if (p >= 1) return;
    }
    if (a->st == ANIM_DEAD && style == 1) {         /* hancur berkeping-keping dari atas */
        int rows = fh / 2, r;
        for (r = 0; r < rows; r++) {
            float delay = (float)r / (float)rows * 0.4f, l = (p - delay) / 0.6f;
            float dx, dy;
            if (l < 0) { l = 0; }
            if (l > 1) { l = 1; }
            dx = sinf(r * 1.7f) * l * 12.0f; dy = l * l * 20.0f;
            DrawTexturePro(s->tex, (Rectangle){sx, (float)(r * 2), src.width, 2},
                           (Rectangle){px - fw / 2 + dx, py - (fh - s->foot) + r * 2 + dy, (float)fw, 2},
                           (Vector2){0, 0}, 0, Fade(WHITE, 1 - l));
        }
        return;
    }
    if (a->st == ANIM_DEAD && style == 3) {         /* tersedot ke satu titik sambil berputar (boss pamungkas) */
        float k = 1 - p * p, al = p < 0.7f ? 1 : 1 - (p - 0.7f) / 0.3f, cy = (fh - s->foot) * 0.5f, spin = p * p * 540.0f;
        if (k < 0.02f) k = 0.02f;
        DrawTexturePro(s->tex, src, (Rectangle){px, py - cy, fw * k, fh * k}, (Vector2){fw * k / 2, cy * k}, spin,
                       (Color){(unsigned char)(255 - 40 * p), (unsigned char)(255 - 140 * p), 255, (unsigned char)(255 * al)});
        return;
    }
    if (a->st == ANIM_DEAD && style == 2) {         /* runtuh: gepeng, memerah, memudar */
        float sq = 1 - 0.55f * p, al = p < 0.6f ? 1 : 1 - (p - 0.6f) / 0.4f;
        float shake = sinf(p * 60) * (1 - p) * 3;
        DrawTexturePro(s->tex, src, (Rectangle){px + shake, py, (float)fw, fh * sq}, (Vector2){org.x, (fh - s->foot) * sq}, 0,
                       (Color){255, (unsigned char)(255 - 120 * p), (unsigned char)(255 - 160 * p), (unsigned char)(255 * al)});
        return;
    }
    {
        float rot = 0, al = 1;
        if (a->st == ANIM_DEAD) { rot = p * 82.0f * (a->flip ? 1.0f : -1.0f); al = p < 0.6f ? 1 : 1 - (p - 0.6f) / 0.4f; }
        DrawTexturePro(s->tex, src, (Rectangle){px, py, (float)fw, (float)fh}, org, rot, Fade(WHITE, al * a->alpha));
        if (a->flash > 0) actor_draw_additive(a, a->flashCol, a->flash > 1 ? 1 : a->flash, 0, 0);
    }
}

/* Pass additif: menyala hanya di atas piksel sprite (kilau damage, aura boss). */
void actor_draw_additive(const Actor *a, Color tint, float amount, int dx, int dy) {
    const Sprite *s = &g_spr[a->spr];
    int fr = frame_for(a), fw = s->fw, fh = s->fh;
    float px = floorf(a->x + a->ox + 0.5f) + dx, py = floorf(a->y + a->oy + 0.5f) + dy;
    if (a->st == ANIM_DEAD || amount <= 0) return;
    BeginBlendMode(BLEND_ADDITIVE);
    DrawTexturePro(s->tex, (Rectangle){(float)(fr * fw), 0, (float)(a->flip ? -fw : fw), (float)fh},
                   (Rectangle){px, py, (float)fw, (float)fh}, (Vector2){(float)(fw / 2), (float)(fh - s->foot)}, 0, Fade(tint, amount));
    EndBlendMode();
}

int actor_foot(const Actor *a) { return g_spr[a->spr].foot; }

void draw_lights(int bg, float t) {
    int i;
    if (g_glow.id == 0) return;
    BeginBlendMode(BLEND_ADDITIVE);
    for (i = 0; i < g_lightCount[bg]; i++) {
        const Light *L = &g_lights[bg][i];
        float fl = L->flick ? 0.80f + 0.14f * sinf(t * 9.0f + L->x * 0.37f) + 0.06f * sinf(t * 23.0f + L->y) : 1.0f;
        float rr = (float)L->r * (L->flick ? 0.96f + 0.04f * fl : 1.0f);
        DrawTexturePro(g_glow, (Rectangle){0, 0, 128, 128}, (Rectangle){floorf(L->x - rr), floorf(L->y - rr), rr * 2, rr * 2},
                       (Vector2){0, 0}, 0, Fade(L->c, 0.50f * fl));
    }
    EndBlendMode();
}

void draw_clouds(int bg, float t, float alpha) {
    Color tint = {196, 186, 230, 255};
    float y = 8, a2 = 0.55f;
    int k;
    if (bg == BG_SHOP || bg == BG_SMITH || g_clouds.id == 0) return;
    if (bg == BG_B_CLIFF) { tint = (Color){255, 140, 110, 255}; y = 20; }
    if (bg == BG_B_VOID)  { tint = (Color){150, 90, 230, 255}; y = 0; a2 = 0.7f; }
    if (bg == BG_END_GOOD) { tint = (Color){255, 190, 140, 255}; y = 40; }
    for (k = 0; k < 2; k++) {
        float sp = k == 0 ? 5.0f : 11.0f, x = -fmodf(t * sp + k * 230.0f, 640.0f), yy = y + k * 46.0f;
        Color c = Fade(tint, alpha * (k == 0 ? 0.55f : a2 * 0.8f));
        DrawTexturePro(g_clouds, (Rectangle){0, 0, 640, 140}, (Rectangle){floorf(x), yy, 640, 140}, (Vector2){0, 0}, 0, c);
        DrawTexturePro(g_clouds, (Rectangle){0, 0, 640, 140}, (Rectangle){floorf(x + 640), yy, 640, 140}, (Vector2){0, 0}, 0, c);
    }
}

void draw_grade(int bg) {   /* multiply: menggelapkan/menyejukkan warna secara halus tanpa shader */
    Color c;
    switch (bg) {
        case BG_B_VOID:   c = (Color){206, 176, 255, 255}; break;
        case BG_B_CLIFF:  c = (Color){255, 218, 200, 255}; break;
        case BG_B_FOREST: case BG_FOREST: c = (Color){196, 214, 255, 255}; break;
        case BG_VILLAGE:  c = (Color){226, 220, 255, 255}; break;
        default: return;
    }
    BeginBlendMode(BLEND_MULTIPLIED);
    DrawRectangle(0, 0, VW, VH, c);
    EndBlendMode();
}
