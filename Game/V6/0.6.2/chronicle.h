#ifndef SO_CHRONICLE_H
#define SO_CHRONICLE_H
/* Jurnal Perjalanan: riwayat permanen sesi (J di GUI). Hanya MENCATAT; tidak pernah mengubah state game. */
#include "journal.h"

extern Journal jr;
void catatMulai(void);                              /* game baru */
void catat(const char *fmt, ...);                   /* paragraf baru */
void catatSambung(const char *fmt, ...);            /* lanjut paragraf yang sama */
void catatEnding(const Player *p, int ending);      /* penutup; selalu tertulis walau jurnal hampir penuh */
void catatSelesai(void);                            /* bebaskan memori */
#endif
