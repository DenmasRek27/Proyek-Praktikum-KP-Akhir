#ifndef ENDING_H
#define ENDING_H

#include "player.h"

#define JALUR_ENDING_MIN 36    /* poin minimal jalur dominan agar ending bertema terbuka */

/* Urutan penting: UI menganggap ending >= ENDING_MANDIRI sebagai akhir "baik". */
typedef enum {
    ENDING_NONE,
    ENDING_GAGAL_KESEHATAN,
    ENDING_GAGAL_MENTAL,
    ENDING_BURONAN,        /* sampai umur 106 dengan karma sangat buruk */
    ENDING_MANDIRI,
    ENDING_KOMUNITAS,
    ENDING_BERTAHAN,
    ENDING_JALUR_AWAL,     /* + indeks jalur */
    ENDING_JUMLAH = ENDING_JALUR_AWAL + JUMLAH_JALUR
} Ending;

Ending cekGagal(const Player *p);
Ending cekMenang(const Player *p);
const char *teksEnding(Ending e);
const char *namaEnding(Ending e);
void tampilEnding(const Player *p, Ending e);

#endif
