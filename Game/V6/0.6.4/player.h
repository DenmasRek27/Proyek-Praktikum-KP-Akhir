#ifndef PLAYER_H
#define PLAYER_H

#include "jalur.h"

#define STAT_MIN 0
#define STAT_MAX 100
#define KARMA_MIN -50
#define KARMA_MAX 50
#define ENERGI_AWAL 3        /* umur <= 16 */
#define ENERGI_DEWASA 5      /* umur > 16 */
#define UMUR_DEWASA 16
#define BONUS_MEMBERSHIP 3
#define UMUR_MIN_MENANG 106
#define JUMLAH_FLAG 128

/* Ambang karma (rentang -50..+50). Positif memakai ">" (lebih dari), negatif memakai "<=". */
#define KARMA_DISKON 40         /* >  : diskon toko 30% */
#define KARMA_BERKAH 30         /* >  : kejadian berkah */
#define KARMA_BAIK 15           /* >  : warga menolong */
#define KARMA_BURUK (-20)       /* <= : harga toko +25%, Pemburu Hadiah */
#define KARMA_TOLAK_DAGANG (-25)/* <= : pedagang menolak berdagang */
#define KARMA_GELAP (-35)       /* <= : kejadian gelap + tanda Buronan (permanen) */
#define DISKON_KARMA_PCT 30
#define NAIK_KARMA_PCT 25

/* Tas ramuan: batas gabungan semua jenis */
#define RAMUAN_KAP_DASAR 10
#define RAMUAN_KAP_TAS 25
#define HARGA_TAS 60

enum { STAT_KESEHATAN, STAT_MENTAL, STAT_KEKAYAAN, STAT_REPUTASI, JUMLAH_STAT };
enum { RAMUAN_HEAL, RAMUAN_DMG, RAMUAN_KARMA, RAMUAN_SEGAR, RAMUAN_TENANG, JUMLAH_RAMUAN };
enum { EQ_PEDANG, EQ_ZIRAH, EQ_AMULET, EQ_BELIUNG, JUMLAH_EQ };   /* tiap equipment punya satu jenis ore (bahan) */
enum { CUACA_CERAH, CUACA_GERIMIS, CUACA_BERKABUT, CUACA_BERANGIN, CUACA_DINGIN, CUACA_PANAS, JUMLAH_CUACA };

/* Nomor flag cerita. Urutan FLG_PEDANG1.. harus sama dengan urutan jalur (3 per jalur). */
enum {
    FLG_HUTAN_MASUK = 0, FLG_HUTAN_DALAM,
    FLG_PEDANG1, FLG_PEDANG2, FLG_PEDANG3,
    FLG_AKAR1, FLG_AKAR2, FLG_AKAR3,
    FLG_KERTAS1, FLG_KERTAS2, FLG_KERTAS3,
    FLG_KANTONG1, FLG_KANTONG2, FLG_KANTONG3,
    FLG_LANGKAH1, FLG_LANGKAH2, FLG_LANGKAH3,
    FLG_LENTERA1, FLG_LENTERA2, FLG_LENTERA3,
    FLG_TAMBANG1, FLG_TAMBANG2, FLG_TAMBANG3,
    FLG_BOS1, FLG_BOS2, FLG_BOS3,
    FLG_KAWAN_DESA, FLG_KAWAN_HUTAN, FLG_KAWAN_PASAR,
    FLG_LUKA_BERAT, FLG_TENAR, FLG_PENGEMBARA,
    FLG_BAIK, FLG_BURUK, FLG_KEJAM,       /* otomatis dari karma (bisa hilang lagi) */
    FLG_BERKAH,                           /* otomatis: karma > KARMA_BERKAH */
    FLG_TANDA,                            /* PERMANEN: karma pernah <= KARMA_GELAP (ending Buronan) */
    FLG_TAS,                              /* memiliki Tas Besar */
    FLG_JUMLAH
};

typedef struct {
    int stat[JUMLAH_STAT];
    int karma;
    int umur;
    int energi;
    int energiMaks;
    int bonusEnergi;            /* dari Membership Pelatihan */
    int ramuan[JUMLAH_RAMUAN];
    int bahan[JUMLAH_EQ];       /* bahan crafting per equipment */
    int levelEq[JUMLAH_EQ];     /* -1 = belum punya, 0..3 */
    int buffDmg;                /* sampai akhir combat */
    int buffKarma;              /* sampai akhir hari */
    int cuaca;                  /* CUACA_* hari ini */
    int jalur[JUMLAH_JALUR];    /* poin afinitas per jalur */
    unsigned char flag[JUMLAH_FLAG / 8];
} Player;

extern const char *NAMA_STAT[JUMLAH_STAT];
extern const char *NAMA_RAMUAN[JUMLAH_RAMUAN];
extern const char *NAMA_EQ[JUMLAH_EQ];
extern const char *NAMA_BAHAN[JUMLAH_EQ];
extern const char *NAMA_CUACA[JUMLAH_CUACA];
extern const int HARGA_RAMUAN[JUMLAH_RAMUAN];
extern const int HARGA_BAHAN[JUMLAH_EQ];      /* harga dasar tiap ore di toko */
extern const int CUACA_BOBOT[JUMLAH_CUACA];
extern const int CUACA_HARGA[JUMLAH_CUACA];   /* % penyesuaian harga toko */
extern const int CUACA_MOOD[JUMLAH_CUACA];    /* keramahan warga */
extern const int CUACA_BURUK[JUMLAH_CUACA];   /* % peluang kejadian buruk */
extern const int CUACA_BAIK[JUMLAH_CUACA];    /* % peluang kejadian baik */

void inisialisasiPlayer(Player *p);
void resetEnergiHarian(Player *p);
int pakaiEnergi(Player *p, int biaya);
void ubahStat(Player *p, int idx, int delta);
void ubahKarma(Player *p, int delta);
void tambahJalur(Player *p, int jalur, int poin);
void tampilStatus(const Player *p);
int karmaEfektif(const Player *p);          /* karma + amulet + buff */
int karmaTotal(const Player *p);            /* + bonus Lentera: dipakai semua lemparan dadu */
int bonusUmum(const Player *p);             /* cuaca + Kertas */
int efekEq(const Player *p, int eq);
int jalurPoin(const Player *p, int jalur);
int tierJalur(const Player *p, int jalur);  /* 0..3 */
int pakaiRamuan(Player *p, int combat);     /* 1 bila ramuan terpakai */
void segarkanFlag(Player *p);               /* flag otomatis: luka berat, tenar, karma */

/* Tas ramuan */
int ramuanTotal(const Player *p);
int ramuanKapasitas(const Player *p);
int tambahRamuan(Player *p, int idx, int n);   /* jumlah yang benar-benar masuk (0..n) */

/* Cuaca dan keramahan */
int moodWarga(const Player *p);                /* cuaca + denda Kantong tingkat 3 */
int pctBuruk(const Player *p);
int pctBaik(const Player *p);

/* Kekurangan jalur (mulai tingkat 2) */
int dendaDmg(const Player *p);                 /* Akar, Lentera: -1 damage */
int dendaMentalTahunan(const Player *p);       /* Pedang: -1 Mental per akhir tahun */
int dendaPulih(const Player *p);               /* Kertas: -1 pemulihan tahunan */
int dendaBiayaHidup(const Player *p);          /* Langkah: +1 biaya hidup */

/* Keuntungan jalur Tambang */
int persenJualDasar(const Player *p);          /* % harga beli yang dibayar toko saat pemain menjual: 50, atau 80 bila reputasi (karma) baik */
int persenJualOre(const Player *p);            /* khusus ore: dasar + bonus jalur Tambang (maks 90) */
int bonusOreTambang(const Player *p);          /* ore tambahan per aksi menambang (tingkat 2+) */

void setFlag(Player *p, int flag);
void clearFlag(Player *p, int flag);
int punyaFlag(const Player *p, int flag);

#endif
