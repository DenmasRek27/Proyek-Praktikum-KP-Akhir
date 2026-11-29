#ifndef V5_ENDING_H
#define V5_ENDING_H

#include "player.h"

#define JALUR_ENDING_MIN 36    /* poin minimal jalur dominan agar ending bertema terbuka */

typedef enum {
    ENDING_NONE,
    ENDING_GAGAL_KESEHATAN,
    ENDING_GAGAL_MENTAL,
    ENDING_GAGAL_MISKIN,
    ENDING_MANDIRI,
    ENDING_KOMUNITAS,
    ENDING_BERTAHAN,       /* sampai umur 106 tanpa syarat khusus */
    ENDING_JALUR_AWAL,     /* + indeks jalur: Pedang, Akar, Kertas, Kantong, Langkah, Lentera */
    ENDING_JUMLAH = ENDING_JALUR_AWAL + JUMLAH_JALUR
} Ending;

Ending cekGagal(const Player *p);    /* dicek setiap langkah */
Ending cekMenang(const Player *p);   /* dicek di akhir tahun */
const char *teksEnding(Ending e);    /* kalimat penutup utama */
const char *namaEnding(Ending e);    /* judul singkat */

#endif
