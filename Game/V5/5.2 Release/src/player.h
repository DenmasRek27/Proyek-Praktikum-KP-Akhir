#ifndef PLAYER_H
#define PLAYER_H

#include "jalur.h"

#define STAT_MIN 0
#define STAT_MAX 100
#define KARMA_MIN -50
#define KARMA_MAX 50
#define ENERGI_AWAL 3      /* umur 1-16 */
#define ENERGI_DEWASA 5    /* umur > 16 */
#define UMUR_DEWASA 16
#define BONUS_MEMBERSHIP 3
#define JUMLAH_FLAG 128    /* 16 byte bitfield */
#define RAMUAN_MAKS 99     /* batas tumpukan per jenis ramuan */
#define BAHAN_MAKS 99
#define EQ_LEVEL_MAKS 3

enum { RAMUAN_HEAL, RAMUAN_DMG, RAMUAN_KARMA, RAMUAN_SEGAR, RAMUAN_TENANG, JUMLAH_RAMUAN_V53 };
#ifndef NO_V53
#define JUMLAH_RAMUAN 5        /* + Penyegar (energi) dan Penenang (mental), dari V5.3 */
#else
#define JUMLAH_RAMUAN 3        /* perilaku asli V0.0.0.3 */
#endif
enum { EQ_PEDANG, EQ_ZIRAH, EQ_AMULET, JUMLAH_EQ };
enum { STAT_KESEHATAN, STAT_MENTAL, STAT_KEKAYAAN, STAT_REPUTASI, JUMLAH_STAT };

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
    int jalur[JUMLAH_JALUR];    /* poin afinitas per jalur hidup (V5.3) */
    unsigned char flag[JUMLAH_FLAG / 8];   /* flag cerita (bitfield) */
} Player;

extern const char *NAMA_STAT[JUMLAH_STAT];
extern const char *NAMA_RAMUAN[JUMLAH_RAMUAN];
extern const char *NAMA_EQ[JUMLAH_EQ];
extern const char *NAMA_BAHAN[JUMLAH_EQ];
extern const int HARGA_RAMUAN[JUMLAH_RAMUAN];

void inisialisasiPlayer(Player *p);
void resetEnergiHarian(Player *p);
int pakaiEnergi(Player *p, int biaya);
void ubahStat(Player *p, int idx, int delta);
void ubahKarma(Player *p, int delta);
void tampilStatus(const Player *p);
int karmaEfektif(const Player *p);          /* karma + amulet + buff */
int efekEq(const Player *p, int eq);        /* 0 bila belum punya */
int pakaiRamuan(Player *p, int combat);     /* 1 bila ramuan terpakai */

/* ---- V5.3: jalur, flag, inventory aman ---- */
void tambahJalur(Player *p, int jalur, int poin);
int  jalurPoin(const Player *p, int jalur);
int  jalurTier(const Player *p, int jalur);   /* 0..3: jumlah flag milestone jalur */
void setFlag(Player *p, int flag);
void clearFlag(Player *p, int flag);
int  punyaFlag(const Player *p, int flag);
int  tambahRamuan(Player *p, int idx, int n);   /* jumlah yang benar-benar masuk (0..n), batas RAMUAN_MAKS */
int  tambahBahan(Player *p, int idx, int n);
int  statPenuh(const Player *p, int idx);

#endif
