/* Uji tanpa layar: bot memainkan ribuan kehidupan lewat API game.h.
 * Pakai: sim [jumlah] [jalur-target 0..5 | -1 acak]   */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

static int pilihBot(int target) {
    int i, k = -1;
    if (target >= 0)
        for (i = 0; i < nopt; i++)
            if (opts[i].kind == 0 /* KD_AKSI */) {
                /* cocokkan lewat label: cari aksi dengan jalur target */
                int n = aksiTotal(), j;
                for (j = 0; j < n; j++) {
                    const Aksi *a = aksiKe(j);
                    if (a->label == NULL) continue;
                    if (a->jalur == target && strcmp(a->label, opts[i].label) == 0) return i;
                }
            }
    /* bot hati-hati: ramuan penyembuh bila sekarat, selain itu acak */
    for (i = 0; i < nopt; i++) {
        if (pl.stat[STAT_KESEHATAN] < 40 && (strstr(opts[i].label, "membuka tas") || strstr(opts[i].label, "meraih ramuan"))) return i;
        if (strstr(opts[i].label, "Aku menyerang")) k = i;
        if (strstr(opts[i].label, "ramuan penyembuh (x")) return i;
    }
    if (k >= 0 && rand() % 4) return k;
    return rand() % nopt;
}

int main(int argc, char **argv) {
    int runs = argc > 1 ? atoi(argv[1]) : 1000, target = argc > 2 ? atoi(argv[2]) : -1;
    int r, cnt[ENDING_JUMLAH] = {0}, maxLen = 0, stuck = 0, maxSteps = 0, flagsSeen[FLG_JUMLAH] = {0}, f;
    long totLen = 0, totSteps = 0;
    for (r = 0; r < runs; r++) {
        int steps = 0;
        gameMulai(1000 + r);
        gameAwal();
        while (!gameSelesai() && steps < 20000) {
            if (nopt <= 0) { printf("run %d: opsi kosong!\n", r); stuck++; break; }
            gamePilih(pilihBot(target));
            steps++;
            for (f = 0; f < FLG_JUMLAH; f++) if (punyaFlag(&pl, f)) flagsSeen[f]++;
        }
        if (!gameSelesai()) { printf("run %d: tidak selesai (umur %d, hari %d)\n", r, pl.umur, hari); stuck++; }
        else cnt[hasil]++;
        if (jr.panjang > maxLen) maxLen = jr.panjang;
        totLen += jr.panjang; totSteps += steps;
        if (steps > maxSteps) maxSteps = steps;
    }
    printf("runs %d  macet %d  langkah rata2 %ld maks %d  buku rata2 %ld maks %d dari %d\n",
           runs, stuck, totSteps / runs, maxSteps, totLen / runs, maxLen, JURNAL_MAKS);
    for (r = 1; r < ENDING_JUMLAH; r++) printf("ending %-2d %-30s %d\n", r, namaEnding(r), cnt[r]);
    printf("flag (pernah dimiliki, per langkah): ");
    for (f = 0; f < FLG_JUMLAH; f++) printf("%d:%d ", f, flagsSeen[f] > 0);
    printf("\n");
    return stuck != 0;
}
