#include <stdio.h>
#include "player.h"
#include "ending.h"
#include "gfx.h"
#include "chronicle.h"

Journal jr;

static void sinkron(void) { gfx_journal_sync(jr.teks, jr.panjang); }

void catatMulai(void) {
    jurnalReset(&jr);
    gfx_journal_sync(NULL, 0);
    catat("Aku membuka mata di tepi hutan yang diselimuti kabut pekat. Tanpa ingatan, tanpa nama, tanpa harta.");
}
void catat(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt); jurnalTulisV(&jr, fmt, ap); va_end(ap);
    sinkron();
}
void catatSambung(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt); jurnalSambungV(&jr, fmt, ap); va_end(ap);
    sinkron();
}
void catatEnding(const Player *p, int ending) {
    int j;
    jurnalModePenting(&jr, 1);
    jurnalTulis(&jr, "========== TAMAT ==========\n%s", namaEnding((Ending)ending));
    jurnalSambung(&jr, "\n\nUmur %d. Kesehatan %d, Mental %d, emas %d, Reputasi %d, Karma %d.", p->umur,
                  p->stat[STAT_KESEHATAN], p->stat[STAT_MENTAL], p->stat[STAT_KEKAYAAN], p->stat[STAT_REPUTASI], p->karma);
    jurnalSambung(&jr, "\nJalur hidupku:");
    for (j = 0; j < JUMLAH_JALUR; j++)
        jurnalSambung(&jr, " %s %d (tingkat %d)%s", JALUR_SINGKAT[j], p->jalur[j], tierJalur(p, j), j + 1 < JUMLAH_JALUR ? "," : ".");
    jurnalModePenting(&jr, 0);
    sinkron();
}
void catatSelesai(void) { jurnalBebas(&jr); }
