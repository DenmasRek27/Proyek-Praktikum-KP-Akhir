#include <stddef.h>
#include "aksi.h"

/* Semua tabel digabung di sini. Tambah tabel baru cukup dengan satu baris di BAGIAN;
 * jumlahnya dihitung otomatis lewat sizeof. */
static const struct { const Aksi *t; const int *n; } BAGIAN[] = {
    { AKSI_UMUM,    &JUMLAH_AKSI_UMUM },
    { AKSI_PEDANG,  &JUMLAH_AKSI_PEDANG },
    { AKSI_AKAR,    &JUMLAH_AKSI_AKAR },
    { AKSI_KERTAS,  &JUMLAH_AKSI_KERTAS },
    { AKSI_KANTONG, &JUMLAH_AKSI_KANTONG },
    { AKSI_LANGKAH, &JUMLAH_AKSI_LANGKAH },
    { AKSI_LENTERA, &JUMLAH_AKSI_LENTERA },
    { AKSI_ACAK,    &JUMLAH_AKSI_ACAK },
    { AKSI_KARMA,   &JUMLAH_AKSI_KARMA },
};
#define NB ((int)(sizeof BAGIAN / sizeof BAGIAN[0]))

const Aksi *aksiBagian(int b, int *jumlah) {
    if (b < 0 || b >= NB) { if (jumlah) *jumlah = 0; return NULL; }
    if (jumlah) *jumlah = *BAGIAN[b].n;
    return BAGIAN[b].t;
}

int aksiTotal(void) {
    int b, t = 0;
    for (b = 0; b < NB; b++) t += *BAGIAN[b].n;
    return t;
}

const Aksi *aksiKe(int i) {
    int b;
    if (i < 0) return NULL;
    for (b = 0; b < NB; b++) {
        if (i < *BAGIAN[b].n) return &BAGIAN[b].t[i];
        i -= *BAGIAN[b].n;
    }
    return NULL;
}

const Aksi *aksiCariId(int id) {
    int b, i;
    for (b = 0; b < NB; b++)
        for (i = 0; i < *BAGIAN[b].n; i++)
            if (BAGIAN[b].t[i].id == id) return &BAGIAN[b].t[i];
    return NULL;
}
