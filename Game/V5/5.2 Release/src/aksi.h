#ifndef SO_AKSI_H
#define SO_AKSI_H

#include "jalur.h"
#include "player.h"
#include "flags.h"

/* Pohon aksi. Setiap baris adalah satu pilihan yang bisa muncul di buku.
 * induk = INDUK_PAGI berarti muncul di hub Hari Aksi.
 * induk = INDUK_ACAK berarti pembuka kejadian Hari Acak (dipilih acak, bukan kartu).
 * induk = INDUK_SUB berarti pembuka sub-kejadian (muncul di tengah aksi lain).
 * induk >= 0 berarti baris itu hanya muncul setelah baris induk dipilih.
 * Inilah yang membuat satu aksi membuka aksi lain di tema yang sama. */

/* Batas bersama mesin dan validator */
#define MAXAKSI 512     /* jumlah baris aksi maksimum yang dimuat mesin */
#define MAXSTK 6        /* kedalaman maksimum navigasi simpul (panjang rantai induk -> anak) */

#define INDUK_PAGI (-2)
#define INDUK_ACAK (-1)
#define INDUK_SUB  (-3)   /* sub-kejadian: dipilih acak saat kolom sub sebuah aksi terpicu */

/* Mode penyelesaian */
enum { M_NORMAL, M_RISIKO, M_PASTI, M_CERITA };

/* Jenis jarahan */
enum { L_NONE, L_RAMUAN, L_RAMUAN_BAHAN, L_BAHAN, L_EMAS };

/* Latar */
enum { LATAR_PERBATASAN, LATAR_HUTAN, LATAR_DESA, LATAR_PASAR, LATAR_SUNGAI, LATAR_TEMPAAN,
       LATAR_BAHAYA, LATAR_RERUNTUHAN, LATAR_PADANG, LATAR_MALAM, LATAR_ALTAR, LATAR_PUNCAK,
       JUMLAH_LATAR };

/* Suasana kartu */
enum { VIBE_TENANG, VIBE_KERJA, VIBE_WASPADA, VIBE_TARUNG, VIBE_BERKAH,
       VIBE_DUKA, VIBE_LAIN, JUMLAH_VIBE };

/* Cuaca harian */
enum { CUACA_CERAH, CUACA_GERIMIS, CUACA_BERKABUT, CUACA_BERANGIN,
       CUACA_DINGIN, CUACA_PANAS, JUMLAH_CUACA };

typedef struct { signed char stat; short lo, hi; } Eff;

typedef struct {
    short id;
    short induk;
    signed char jalur;          /* JALUR_* atau JALUR_NONE */
    unsigned char bobot;        /* poin afinitas yang diberikan */
    unsigned char minAge;
    unsigned char energi;
    unsigned char mode;
    unsigned char vibe;
    unsigned char bg;
    unsigned char enc;          /* % memicu pertarungan */
    unsigned char sub;          /* % memicu sub-kejadian */
    signed char karma;
    unsigned char loot;
    short perluFlag;            /* -1 = tanpa syarat */
    short tolakFlag;            /* -1 = tanpa syarat */
    short beriFlag;             /* -1 = tidak memberi */
    unsigned char sekali;       /* 1 = hilang setelah dipakai */
    unsigned char cuacaMin, cuacaMaks;
    Eff e[2];
    Eff bad[2];
    const char *label;          /* kalimat pilihan di kartu */
    const char *lanjut;         /* prosa yang ditulis saat simpul dibuka */
} AksiCerita;

/* Registry: tabel-tabel dipecah per berkas lalu digabung di aksi_registry.c */
extern const AksiCerita AKSI_UMUM[];
extern const int JUMLAH_AKSI_UMUM;
extern const AksiCerita AKSI_PEDANG[];
extern const int JUMLAH_AKSI_PEDANG;
extern const AksiCerita AKSI_AKAR[];
extern const int JUMLAH_AKSI_AKAR;
extern const AksiCerita AKSI_KERTAS[];
extern const int JUMLAH_AKSI_KERTAS;
extern const AksiCerita AKSI_KANTONG[];
extern const int JUMLAH_AKSI_KANTONG;
extern const AksiCerita AKSI_LANGKAH[];
extern const int JUMLAH_AKSI_LANGKAH;
extern const AksiCerita AKSI_LENTERA[];
extern const int JUMLAH_AKSI_LENTERA;
extern const AksiCerita AKSI_ACAK[];
extern const int JUMLAH_AKSI_ACAK;


int aksiTotal(void);
const AksiCerita *aksiKe(int indeks);              /* indeks global 0..aksiTotal()-1 */
const AksiCerita *aksiCariId(int id);              /* NULL bila tak ada */
const AksiCerita *aksiBagian(int bagian, int *jumlah);

#endif
