#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "journal.h"

static const char CATATAN_PENUH[] =
    "\n\n[Buku catatan sudah penuh. Kejadian berikutnya tidak lagi tertulis, tetapi hidupku terus berjalan.]";

/* Pastikan ada ruang untuk `n` byte tambahan + NUL. Mengembalikan 1 bila siap. */
static int pastikan(Journal *j, long long butuh) {
    long long kap;
    char *baru;
    if (butuh + 1 > (long long)j->batas) return 0;
    if (j->teks && butuh + 1 <= (long long)j->kapasitas) return 1;
    kap = j->kapasitas > 0 ? j->kapasitas : JURNAL_AWAL;
    while (kap < butuh + 1) kap *= 2;
    if (kap > (long long)j->batas) kap = j->batas;
    if (kap < butuh + 1) return 0;
    baru = (char *)realloc(j->teks, (size_t)kap);
    if (!baru) return 0;                                  /* gagal alokasi = diperlakukan seperti penuh */
    j->teks = baru;
    j->kapasitas = (int)kap;
    return 1;
}

static void tambahBebas(Journal *j, const char *b, int n) {
    long long butuh;
    long long ruangBiasa;
    if (!j || !b || n <= 0) return;
    if (!j->teks) jurnalReset(j);
    if (!j->teks) return;
    butuh = (long long)j->panjang + n;
    ruangBiasa = (long long)j->batas - JURNAL_CADANGAN;
    if (ruangBiasa < 0) ruangBiasa = 0;
    if ((!j->penting && butuh + 1 > ruangBiasa) || !pastikan(j, butuh)) {
        /* Ditolak utuh. Tulis catatan sekali memakai cadangan. */
        j->ditolak++;
        j->terpotong += n;
        if (!j->penuh) {
            j->penuh = 1;
            int c = (int)sizeof CATATAN_PENUH - 1;
            if (pastikan(j, (long long)j->panjang + c)) {
                memcpy(j->teks + j->panjang, CATATAN_PENUH, (size_t)c + 1);
                j->panjang += c;
                j->versi++;
            }
        }
        return;
    }
    memcpy(j->teks + j->panjang, b, (size_t)n);
    j->panjang += n;
    j->teks[j->panjang] = 0;
    j->versi++;
}

void jurnalReset(Journal *j) {
    if (!j) return;
    if (j->batas <= 0) j->batas = JURNAL_MAKS;
    if (!j->teks) {
        j->kapasitas = 0;
        if (!pastikan(j, 0)) { j->kapasitas = 0; j->panjang = 0; return; }
    }
    j->teks[0] = 0;
    j->panjang = 0;
    j->penuh = 0; j->terpotong = 0; j->ditolak = 0; j->penting = 0;
    j->versi++;
}

void jurnalBebas(Journal *j) {
    if (!j) return;
    free(j->teks);
    j->teks = NULL;
    j->panjang = j->kapasitas = 0;
}

void jurnalAturBatas(Journal *j, int batas) {
    if (!j) return;
    if (batas < 64) batas = 64;
    if (batas > JURNAL_MAKS) batas = JURNAL_MAKS;
    j->batas = batas;
}

void jurnalModePenting(Journal *j, int aktif) { if (j) j->penting = aktif ? 1 : 0; }

/* Format tanpa batas panjang tetap: bila hasil melebihi buffer tumpukan, alokasikan pas.
 * Awalan dan isi ditulis sebagai SATU potongan agar penolakan tak meninggalkan awalan yatim. */
static void formatTulis(Journal *j, const char *awalan, const char *fmt, va_list ap) {
    char tmp[1024];
    char *besar = NULL;
    va_list ap2;
    int n, pl = awalan ? (int)strlen(awalan) : 0;
    if (!j || !fmt || pl >= (int)sizeof tmp) return;
    va_copy(ap2, ap);
    if (pl) memcpy(tmp, awalan, (size_t)pl);
    n = vsnprintf(tmp + pl, sizeof tmp - (size_t)pl, fmt, ap);
    if (n < 0) { va_end(ap2); return; }
    if ((size_t)(n + pl) < sizeof tmp) {
        tambahBebas(j, tmp, n + pl);
    } else {
        besar = (char *)malloc((size_t)n + (size_t)pl + 1);
        if (besar) {
            if (pl) memcpy(besar, awalan, (size_t)pl);
            vsnprintf(besar + pl, (size_t)n + 1, fmt, ap2);
            tambahBebas(j, besar, n + pl);
            free(besar);
        } else {                                          /* tak bisa memformat utuh: catat sebagai ditolak */
            j->ditolak++; j->terpotong += n; j->penuh = 1;
        }
    }
    va_end(ap2);
}

void jurnalTulisV(Journal *j, const char *fmt, va_list ap) {
    formatTulis(j, (j && j->panjang > 0) ? "\n\n" : NULL, fmt, ap);
}

void jurnalSambungV(Journal *j, const char *fmt, va_list ap) {
    formatTulis(j, NULL, fmt, ap);
}

void jurnalTulis(Journal *j, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    jurnalTulisV(j, fmt, ap);
    va_end(ap);
}

void jurnalSambung(Journal *j, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    jurnalSambungV(j, fmt, ap);
    va_end(ap);
}

void jurnalParagraf(Journal *j) {
    if (j && j->panjang > 0 && j->teks && j->teks[j->panjang - 1] != '\n') tambahBebas(j, "\n\n", 2);
}
