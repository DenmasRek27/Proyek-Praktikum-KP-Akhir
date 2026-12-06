/* Bot uji tanpa layar. Mengimplementasikan jembatan GFX (gx_*, gfx_*) sendiri, jadi mesin
 * yang diuji identik dengan build grafis. Pakai: sim [jumlah] [seed-awal] [-v] */
#define GFX_KEEP_PRINTF
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <setjmp.h>
#include "gfx.h"
#include "game.h"
#include "ending.h"
#include "player.h"

#define NL 96
#define LL 256
static char lines[NL][LL];
static int nl = 0;
static char cur[LL * 4];
static const Player *att;
static int endingGot, calls, verbose, bossWins, fights;
static jmp_buf jb;
static unsigned bs = 12345;

static int brnd(int n) { bs = bs * 1664525u + 1013904223u; return (int)((bs >> 8) % (unsigned)n); }

static void pushLine(const char *s) {
    if (nl == NL) { memmove(lines[0], lines[1], (size_t)(NL - 1) * LL); nl--; }
    snprintf(lines[nl++], LL, "%s", s);
}
int gx_printf(const char *fmt, ...) {
    char tmp[4096]; va_list ap; int n, i;
    va_start(ap, fmt); n = vsnprintf(tmp, sizeof tmp, fmt, ap); va_end(ap);
    if (verbose) fputs(tmp, stdout);
    for (i = 0; tmp[i]; i++) {
        size_t l = strlen(cur);
        if (tmp[i] == '\n') { pushLine(cur); cur[0] = 0; }
        else if (l < sizeof cur - 1) { cur[l] = tmp[i]; cur[l + 1] = 0; }
    }
    return n;
}

static const char *opt[32];
static int starts(const char *s, const char *p) { return !strncmp(s, p, strlen(p)); }

int gx_pilih(int min, int max) {
    int n = max - min + 1, i, k, pick = min, found = 0;
    const Player *p = att;
    if (cur[0]) { pushLine(cur); cur[0] = 0; }
    if (++calls > 400000) longjmp(jb, 1);
    for (k = 0; k < n && k < 32; k++) opt[k] = "";
    for (i = nl - 1; i >= 0; i--) {
        char *end; long num = strtol(lines[i], &end, 10);
        if (end != lines[i] && end[0] == '.' && end[1] == ' ' && num >= min && num <= max) { if (!opt[num - min][0]) { opt[num - min] = end + 2; found++; } }
        else if (found) break;
    }
    if (verbose) { printf("   [bot] "); }
    /* kebijakan */
    if (n == 1) pick = min;
    else if (starts(opt[0], "Serang") && n == 5 && starts(opt[4], "Kabur")) {           /* menu combat */
        if (p->stat[STAT_KESEHATAN] < 45 && p->ramuan[0] > 0) pick = min + 2;
        else if (p->stat[STAT_KESEHATAN] < 40) pick = min + 4;      /* kabur (boss: gagal, tapi tak ada pilihan lebih baik) */
        else pick = min;
    } else if (starts(opt[0], "Serangan Biasa")) {                                      /* jurus */
        int best = -1;
        for (k = n - 2; k >= 0; k--) if (!strstr(opt[k], "jeda")) { best = k; break; }
        pick = min + (best >= 0 ? best : n - 1);
        if (best < 0) pick = min + n - 1;
    } else if (starts(opt[0], "Buang ")) {                                              /* submenu buang: buang jenis terbanyak selain Penyembuh */
        int bestk = n - 1, bestn = 0;
        for (k = 0; k < n - 1; k++) {
            int q = 0; const char *x = strstr(opt[k], "(x"); if (x) q = atoi(x + 2);
            if (!strstr(opt[k], "Penyembuh") && q > bestn) { bestn = q; bestk = k; }
        }
        pick = min + bestk;
    } else if (starts(opt[0], "Ramuan Penyembuh (x")) {                                 /* tas ramuan */
        pick = min + n - 1;
        { int tot = 0, kk; for (kk = 0; kk < 5; kk++) tot += p->ramuan[kk];
          if (n == 7 && tot >= 10 + 15 * (p->flag[FLG_TAS >> 3] >> (FLG_TAS & 7) & 1) && p->ramuan[0] < 6) pick = min + 5; }
        if (p->stat[STAT_KESEHATAN] < 60 && p->ramuan[0] > 0) pick = min;
        else if (p->stat[STAT_MENTAL] < 30 && p->ramuan[4] > 0) pick = min + 4;
        else if (p->energi < 2 && p->ramuan[3] > 0 && !strstr(opt[3], "di luar") ) pick = min + 3;
    } else if (starts(opt[0], "Buka toko")) {                                          /* pedagang */
        k = brnd(100);
        pick = k < 15 ? min + 1 : k < 35 ? min : min + 2;
        if (pick == min) { /* bila pernah masuk toko, lanjut menawar keluar nanti */ }
    } else if (strstr(opt[n - 1], "Keluar") && strstr(opt[0], " g")) {                 /* toko / pandai besi */
        k = brnd(100);
        if (strstr(opt[0], "Rakit") || strstr(opt[0], "Tingkatkan") || strstr(opt[0], "Pedang")) {
            pick = (p->stat[STAT_KEKAYAAN] > 20 && k < 85) ? min + brnd(3) : min + n - 1;
        } else if (n >= 2 && starts(opt[n - 2], "Tas Besar") && !strstr(opt[n - 2], "dimiliki") && p->stat[STAT_KEKAYAAN] > 70 && k < 70) pick = min + n - 2;   /* beli Tas Besar */
        else pick = (p->stat[STAT_KEKAYAAN] > 10 && p->ramuan[0] < 6 && k < 80) ? min : (p->stat[STAT_KEKAYAAN] > 12 && k < 90 ? min + 5 + brnd(3) : min + n - 1);
    } else {                                                                            /* hub dan pohon aksi */
        int ncard = 0, hub = 0;
        for (k = 0; k < n; k++) {
            if (strstr(opt[k], "kerja hari") || starts(opt[k], "Mengakhiri hari")) hub = 1;
        }
        if (hub) {
            for (k = 0; k < n; k++)
                if (starts(opt[k], "Mampir ke toko") || starts(opt[k], "Melihat pilihan")) break;
            ncard = k;
            if (brnd(100) < 25 && p->stat[STAT_KEKAYAAN] > 14) { for (k = 0; k < n; k++) if (starts(opt[k], brnd(2) ? "Mampir ke toko" : "Mampir ke bengkel")) { pick = min + k; break; } }
            else if (p->stat[STAT_KESEHATAN] < 40 && p->ramuan[0] > 0) { for (k = 0; k < n; k++) if (starts(opt[k], "Membuka tas")) pick = min + k; }
            else if (p->ramuan[0] < 6 && p->ramuan[0] + p->ramuan[1] + p->ramuan[2] + p->ramuan[3] + p->ramuan[4] >= 10 + 15 * ((p->flag[FLG_TAS >> 3] >> (FLG_TAS & 7)) & 1) && brnd(100) < 70)
                { for (k = 0; k < n; k++) if (starts(opt[k], "Membuka tas")) pick = min + k; }
            else if (ncard == 0 || brnd(100) < 6) pick = min + n - 1;
            else if (brnd(100) < 8) { for (k = 0; k < n; k++) if (starts(opt[k], "Meracik")) { pick = min + k; break; } if (pick == min) pick = min + brnd(ncard); }
            else pick = min + (brnd(100) < 55 ? 0 : brnd(ncard));
            if (starts(opt[pick - min], "Mengakhiri") && ncard > 0 && brnd(100) < 85) pick = min;
        } else {
            int cand[32], nc = 0;
            for (k = 0; k < n; k++) if (!starts(opt[k], "Kembali ke jalan")) cand[nc++] = k;
            pick = min + (nc ? cand[brnd(nc)] : n - 1);
        }
    }
    if (verbose) printf("%d. %s\n", pick, opt[pick - min]);
    nl = 0;
    return pick;
}
void gx_lanjut(void) { if (cur[0]) { pushLine(cur); cur[0] = 0; } nl = 0; }
void gx_bersih(void) { nl = 0; cur[0] = 0; }
void gfx_attach(const Player *p) { att = p; }
void gfx_scene_set(int s) { (void)s; }
void gfx_push(int s) { (void)s; }
void gfx_pop(void) {}
void gfx_battle_begin(const char *n, int j, int t, int h) { (void)n; (void)j; (void)t; (void)h; fights++; }
void gfx_battle_status(int k) { (void)k; }
void gfx_battle_end(void) {}
void gfx_event(int t, int a, int b) { (void)t; (void)a; (void)b; }
static int ageHist[120];
void gfx_ending(int e) { endingGot = e; if (att && att->umur < 120) ageHist[att->umur]++; }
void gfx_combat_state(int m, int h) { (void)m; (void)h; }
void gfx_opt_info(int n, const char *s) { (void)n; (void)s; }
static char jtail[400000]; static int jlen2 = 0, showJ = 0;
void gfx_journal_sync(const char *t, int n) { if (!t || n <= 0) { jlen2 = 0; return; } if (n >= (int)sizeof jtail) n = (int)sizeof jtail - 1; memcpy(jtail, t, (size_t)n); jtail[n] = 0; jlen2 = n; }

int main(int argc, char **argv) {
    int runs = 1000, seed0 = 1000, r, cnt[ENDING_JUMLAH] = {0}, stuck = 0, a, ageSum = 0;
    long tc = 0;
    for (a = 1; a < argc; a++) {
        if (!strcmp(argv[a], "-v")) verbose = 1;
        else if (!strcmp(argv[a], "-j")) showJ = 1;
        else if (a == 1) runs = atoi(argv[a]);
        else if (a == 2) seed0 = atoi(argv[a]);
    }
    for (r = 0; r < runs; r++) {
        endingGot = 0; calls = 0; nl = 0; cur[0] = 0; bs = 777u + (unsigned)r;
        srand((unsigned)(seed0 + r));
        if (setjmp(jb)) { printf("run %d: MACET (lebih dari 400000 pilihan)\n", r); stuck++; continue; }
        jalankanGame();
        cnt[endingGot]++; tc += calls;
        if (showJ && jlen2 > 0) { printf("%s\n----\n", jtail); }
    }
    printf("runs %d  macet %d  pilihan rata2 %ld\n", runs, stuck, runs ? tc / runs : 0);
    for (r = 1; r < ENDING_JUMLAH; r++) printf("ending %-2d %-30s %d\n", r, namaEnding((Ending)r), cnt[r]);
    printf("umur saat tamat:"); for (r = 0; r < 120; r++) if (ageHist[r]) printf(" %d:%d", r, ageHist[r]); printf("\n");
    (void)ageSum; (void)bossWins;
    return stuck != 0;
}
