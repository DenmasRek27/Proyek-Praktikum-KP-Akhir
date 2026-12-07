#ifndef V6_AKSI_H
#define V6_AKSI_H

#include "jalur.h"
#include "player.h"

/* Pohon aksi (dari V5.2). induk = INDUK_PAGI: muncul di hub Hari Aksi.
 * INDUK_ACAK: pembuka Hari Acak. INDUK_SUB: sub-kejadian tengah aksi lain.
 * induk >= 0: hanya muncul setelah baris induk dipilih. */
#define INDUK_PAGI (-2)
#define INDUK_ACAK (-1)
#define INDUK_SUB  (-3)

enum { M_NORMAL, M_RISIKO, M_PASTI, M_CERITA };
enum { L_NONE, L_RAMUAN, L_RAMUAN_BAHAN, L_BAHAN, L_EMAS };
enum { BG_PERBATASAN, BG_HUTAN, BG_DESA, BG_PASAR, BG_SUNGAI, BG_TEMPAAN,
       BG_BAHAYA, BG_RERUNTUHAN, BG_PADANG, BG_MALAM, BG_ALTAR, BG_PUNCAK, JUMLAH_BG };
enum { VIBE_TENANG, VIBE_KERJA, VIBE_WASPADA, VIBE_TARUNG, VIBE_BERKAH, VIBE_DUKA, VIBE_LAIN, JUMLAH_VIBE };

typedef struct { signed char stat; short lo, hi; } Eff;

typedef struct {
    short id, induk;
    signed char jalur;
    unsigned char bobot, minAge, energi, mode, vibe, bg, enc, sub;
    signed char karma;
    unsigned char loot;
    short perluFlag, tolakFlag, beriFlag;
    unsigned char sekali, cuacaMin, cuacaMaks;
    Eff e[2];
    Eff bad[2];
    const char *label;
    const char *lanjut;
} Aksi;

extern const Aksi AKSI_UMUM[];    extern const int JUMLAH_AKSI_UMUM;
extern const Aksi AKSI_PEDANG[];  extern const int JUMLAH_AKSI_PEDANG;
extern const Aksi AKSI_AKAR[];    extern const int JUMLAH_AKSI_AKAR;
extern const Aksi AKSI_KERTAS[];  extern const int JUMLAH_AKSI_KERTAS;
extern const Aksi AKSI_KANTONG[]; extern const int JUMLAH_AKSI_KANTONG;
extern const Aksi AKSI_LANGKAH[]; extern const int JUMLAH_AKSI_LANGKAH;
extern const Aksi AKSI_LENTERA[]; extern const int JUMLAH_AKSI_LENTERA;
extern const Aksi AKSI_TAMBANG[]; extern const int JUMLAH_AKSI_TAMBANG;
extern const Aksi AKSI_ACAK[];    extern const int JUMLAH_AKSI_ACAK;
extern const Aksi AKSI_KARMA[];   extern const int JUMLAH_AKSI_KARMA;

int aksiTotal(void);
const Aksi *aksiKe(int indeks);
const Aksi *aksiCariId(int id);
const Aksi *aksiBagian(int bagian, int *jumlah);
int aksiBatasUmur(int id);   /* umur terakhir aksi ini masih muncul; 0 = tanpa batas */

#endif
