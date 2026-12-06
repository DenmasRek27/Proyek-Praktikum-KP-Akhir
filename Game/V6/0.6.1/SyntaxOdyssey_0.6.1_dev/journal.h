#ifndef SO_JOURNAL_H
#define SO_JOURNAL_H

#include <stdarg.h>

/* Buku catatan: buffer teks yang hanya bertambah. Seluruh hidup tertulis di sini dan
 * bisa dibaca ulang; pemecahan halaman dilakukan UI (book.c).
 *
 * V5.3: buffer kini tumbuh di heap (awal JURNAL_AWAL) sampai batas keras JURNAL_MAKS.
 * Setiap penulisan memeriksa kapasitas lebih dulu. Bila batas tercapai:
 *   - teks biasa DITOLAK UTUH (tidak pernah dipotong di tengah kalimat),
 *   - sebuah catatan "buku penuh" ditulis satu kali,
 *   - `terpotong` menghitung byte yang ditolak, `penuh` menjadi 1,
 *   - JURNAL_CADANGAN byte terakhir tetap tersedia untuk teks penting (ending).
 * Dengan begitu tidak ada kehilangan yang diam-diam, dan ending selalu tertulis. */

#define JURNAL_AWAL     65536
#define JURNAL_MAKS     1048576       /* batas keras 1 MiB (pemakaian terukur < 100 KB) */
#define JURNAL_CADANGAN 4096          /* khusus teks penting (ending) */

typedef struct {
    char *teks;         /* selalu berakhir NUL setelah jurnalReset */
    int panjang;
    int kapasitas;      /* ukuran alokasi saat ini */
    int batas;          /* batas keras yang berlaku (default JURNAL_MAKS) */
    int versi;          /* naik setiap kali ada tambahan */
    int penuh;          /* 1 bila ada teks yang ditolak karena batas */
    int terpotong;      /* jumlah byte yang ditolak */
    int ditolak;        /* jumlah penulisan yang ditolak */
    int penting;        /* 1 = boleh memakai cadangan */
} Journal;

void jurnalReset(Journal *j);                         /* alokasi bila perlu, kosongkan */
void jurnalBebas(Journal *j);                         /* lepaskan memori (akhir program/tes) */
void jurnalAturBatas(Journal *j, int batas);          /* untuk uji; batas dijepit ke [64, JURNAL_MAKS] */
void jurnalModePenting(Journal *j, int aktif);

void jurnalTulis(Journal *j, const char *fmt, ...);   /* tambah paragraf baru */
void jurnalSambung(Journal *j, const char *fmt, ...); /* lanjut kalimat yang sama */
void jurnalTulisV(Journal *j, const char *fmt, va_list ap);
void jurnalSambungV(Journal *j, const char *fmt, va_list ap);
void jurnalParagraf(Journal *j);                      /* paksa baris baru */

#endif
