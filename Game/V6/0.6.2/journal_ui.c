/* journal_ui.c — penampil Jurnal Perjalanan (overlay): riwayat permanen sesi, dengan scroll dan halaman.
 * Hanya MEMBACA cermin jurnal dari jembatan; tidak pernah menulis ke state game. */
#include <stdio.h>
#include <string.h>
#include "gfx_ui.h"
#include "audio.h"

#define JT_CAP 98304
#define JR_CAP 4000
#define LINE_H 11

static char jtext[JT_CAP];
static WrapRow jrows[JR_CAP];
static int njr = 0, top = 0, active = 0;
static unsigned jserial = 0;

static void add_rows(const char *line, int w) {
    WrapRow tmp[24]; int k, got;
    if (!line[0]) { got = 1; tmp[0].s[0] = 0; tmp[0].blank = 1; tmp[0].abs = 0; }
    else got = ui_wrap(line, w, ui_fs(), tmp, 24, 0);
    for (k = 0; k < got; k++) {
        if (njr >= JR_CAP) { memmove(jrows, jrows + 1000, sizeof(WrapRow) * (size_t)(JR_CAP - 1000)); njr = JR_CAP - 1000; }   /* penuh: buang yang tertua */
        jrows[njr++] = tmp[k];
    }
}

static int per_page(void) { return 26; }

void journal_ui_open(void) {
    const char *p; char line[GFXB_LINE];
    int n = gfxb_journal_get(jtext, JT_CAP, &jserial), a = 0, b;
    njr = 0;
    (void)n;
    for (p = jtext; ; ) {                         /* pecah per baris asli, lalu bungkus sesuai lebar panel */
        const char *e = strchr(p, '\n');
        b = e ? (int)(e - p) : (int)strlen(p);
        if (b >= GFXB_LINE) b = GFXB_LINE - 1;
        memcpy(line, p, (size_t)b); line[b] = 0;
        add_rows(line, 566);
        a++;
        if (!e) break;
        p = e + 1;
    }
    while (njr > 0 && jrows[njr - 1].blank) njr--;
    top = njr > per_page() ? njr - per_page() : 0;   /* mulai dari catatan terbaru */
    active = 1;
    audio_sfx(SFX_UI_OK);
}
void journal_ui_close(void) { active = 0; audio_sfx(SFX_UI_BACK); }
int  journal_ui_active(void) { return active; }

void journal_ui_update(const Input *in) {
    int pg = per_page(), maxTop = njr > pg ? njr - pg : 0, before = top;
    if (in->up)    top -= 1;
    if (in->down)  top += 1;
    if (in->left)  top -= pg;
    if (in->right) top += pg;
    top = ui_clampi(top, 0, maxTop);
    if (top != before) audio_sfx(SFX_UI_MOVE);
    if (in->back || in->ok) journal_ui_close();
}

void journal_ui_draw(void) {
    int pg = per_page(), i, y = 36, pages, page, maxTop = njr > pg ? njr - pg : 0;
    DrawRectangle(0, 0, VW, VH, Fade(BLACK, 0.72f));
    ui_panel_c(16, 10, 608, 340, C_BORDER2);
    ui_text_shadow("JURNAL PERJALANAN", 30, 18, ui_fs(), C_GOLD);
    DrawRectangle(28, 31, 584, 1, C_BORDER);
    if (njr == 0) ui_text_shadow("(Jurnal masih kosong. Petualanganmu akan tercatat di sini.)", 30, 44, ui_fs(), C_DIM);
    for (i = 0; i < pg && top + i < njr; i++) {
        const WrapRow *r = &jrows[top + i];
        if (!r->blank) ui_text_shadow(r->s, 30, y + i * LINE_H, ui_fs(), C_TEXT);
    }
    if (maxTop > 0) {   /* bilah gulir */
        int bh = 280, th = bh * pg / (njr > pg ? njr : pg); if (th < 12) th = 12;
        DrawRectangle(616, y, 3, bh, (Color){40, 32, 52, 255});
        DrawRectangle(616, y + (bh - th) * top / maxTop, 3, th, C_GOLD);
    }
    pages = njr > 0 ? (njr + pg - 1) / pg : 1;
    page = njr > pg ? (top + pg - 1) / pg + 1 : 1; if (page > pages) page = pages;
    DrawRectangle(28, 328, 584, 1, C_BORDER);
    ui_text_shadow(TextFormat("Hal %d/%d", page, pages), 30, 333, ui_fs(), C_TEXT);
    ui_text_shadow("Atas/Bawah: gulir   Kiri/Kanan: halaman   J / Esc: tutup", 640 - 30 - ui_text_w("Atas/Bawah: gulir   Kiri/Kanan: halaman   J / Esc: tutup", ui_fs()), 333, ui_fs(), C_DIM);
}
