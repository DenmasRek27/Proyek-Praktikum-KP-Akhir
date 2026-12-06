#ifndef ENDING_H
#define ENDING_H

#include "player.h"

#define UMUR_MIN_MENANG 106
#define JALUR_ENDING_MIN 36    /* poin minimal jalur dominan agar ending bertema terbuka (V5.3) */

typedef enum {
    ENDING_NONE,
    ENDING_GAGAL_KESEHATAN,
    ENDING_GAGAL_MENTAL,
    ENDING_GAGAL_MISKIN,
    ENDING_MANDIRI,
    ENDING_KOMUNITAS,
    ENDING_BERTAHAN,  /* sampai umur 106 tanpa syarat khusus */
    ENDING_JALUR_AWAL,                        /* + indeks jalur: Pedang, Akar, Kertas, Kantong, Langkah, Lentera (V5.3) */
    ENDING_JUMLAH = ENDING_JALUR_AWAL + JUMLAH_JALUR
} Ending;

Ending cekGagal(const Player *p);   /* dicek setiap hari */
Ending cekMenang(const Player *p);  /* dicek di akhir tahun */
void tampilEnding(Ending e);
const char *namaEnding(Ending e);   /* judul singkat */

#endif
