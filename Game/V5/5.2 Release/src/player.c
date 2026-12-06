#include <stdio.h>
#include <string.h>
#include "player.h"
#include "flags.h"
#include "item.h"
#include "util.h"

const char *NAMA_STAT[JUMLAH_STAT] = { "Kesehatan", "Mental", "Kekayaan", "Reputasi" };

#ifndef NO_V53
const char *NAMA_RAMUAN[JUMLAH_RAMUAN] = { "Ramuan Penyembuh", "Ramuan Kekuatan", "Ramuan Keberuntungan", "Ramuan Penyegar", "Ramuan Penenang" };
const int HARGA_RAMUAN[JUMLAH_RAMUAN] = { 6, 8, 8, 7, 7 };
#else
const char *NAMA_RAMUAN[JUMLAH_RAMUAN] = { "Ramuan Penyembuh", "Ramuan Kekuatan", "Ramuan Keberuntungan" };
const int HARGA_RAMUAN[JUMLAH_RAMUAN] = { 6, 8, 8 };
#endif
const char *NAMA_EQ[JUMLAH_EQ] = { "Pedang", "Baju Zirah", "Amulet Keberuntungan" };
const char *NAMA_BAHAN[JUMLAH_EQ] = { "Bijih Besi", "Kulit Keras", "Batu Permata" };
/* efek per level 0..3: damage+, damage masuk-, karma+ */
static const int EFEK[JUMLAH_EQ][4] = { {3,5,8,12}, {1,2,3,5}, {5,10,15,25} };

void inisialisasiPlayer(Player *p) {
    int i;
    if (!p) return;
    memset(p, 0, sizeof *p);
    for (i = 0; i < JUMLAH_EQ; i++) p->levelEq[i] = -1;
    p->stat[STAT_KESEHATAN] = 70;
    p->stat[STAT_MENTAL]    = 60;
    p->stat[STAT_KEKAYAAN]  = 30;
    p->stat[STAT_REPUTASI]  = 20;
    p->energiMaks = p->energi = ENERGI_AWAL;
}

void resetEnergiHarian(Player *p) {
    if (!p) return;
    p->energiMaks = (p->umur <= UMUR_DEWASA ? ENERGI_AWAL : ENERGI_DEWASA) + p->bonusEnergi;
    p->energi = p->energiMaks;
    p->buffKarma = 0;
}

int pakaiEnergi(Player *p, int biaya) {
    if (!p) return 0;
    if (biaya <= 0) return 1;
    if (p->energi < biaya) return 0;
    p->energi -= biaya;
    return 1;
}

void ubahStat(Player *p, int idx, int delta) {
    if (!p || idx < 0 || idx >= JUMLAH_STAT) return;
    p->stat[idx] = batasi(tambahJenuh(p->stat[idx], delta), STAT_MIN, STAT_MAX);
}

void ubahKarma(Player *p, int delta) {
    if (!p) return;
    p->karma = batasi(tambahJenuh(p->karma, delta), KARMA_MIN, KARMA_MAX);
}

void tampilStatus(const Player *p) {
    int i;
    printf("\n--- Umur %d | Energi %d/%d | Karma %d | Ramuan %d/%d/%d",
           p->umur, p->energi, p->energiMaks, p->karma,
           p->ramuan[RAMUAN_HEAL], p->ramuan[RAMUAN_DMG], p->ramuan[RAMUAN_KARMA]);
#ifndef NO_V53
    printf("/%d/%d", p->ramuan[RAMUAN_SEGAR], p->ramuan[RAMUAN_TENANG]);
#endif
    printf(" ---\n");
    for (i = 0; i < JUMLAH_STAT; i++) {
        printf("%-10s: %3d/%d\n", NAMA_STAT[i], p->stat[i], STAT_MAX);
    }
}

int efekEq(const Player *p, int eq) {
    int lv;
    if (!p || eq < 0 || eq >= JUMLAH_EQ) return 0;
    lv = p->levelEq[eq];
    if (lv < 0) return 0;
    return EFEK[eq][lv > EQ_LEVEL_MAKS ? EQ_LEVEL_MAKS : lv];
}

int karmaEfektif(const Player *p) {
    if (!p) return 0;
#ifndef NO_V53
    return p->karma + p->buffKarma + efekEq(p, EQ_AMULET) + 3 * jalurTier(p, JALUR_LENTERA);   /* perk jalur Lentera */
#else
    return p->karma + p->buffKarma + efekEq(p, EQ_AMULET);
#endif
}

/* ---------------- V5.3: jalur, flag, inventory aman ---------------- */
void tambahJalur(Player *p, int jalur, int poin) {
    if (!p || jalur < 0 || jalur >= JUMLAH_JALUR) return;
    p->jalur[jalur] = batasi(tambahJenuh(p->jalur[jalur], poin), 0, JALUR_MAKS);
}

int jalurPoin(const Player *p, int jalur) {
    if (!p || jalur < 0 || jalur >= JUMLAH_JALUR) return 0;
    return p->jalur[jalur];
}

void setFlag(Player *p, int flag) {
    if (!p || flag < 0 || flag >= JUMLAH_FLAG) return;
    p->flag[flag >> 3] |= (unsigned char)(1u << (flag & 7));
}
void clearFlag(Player *p, int flag) {
    if (!p || flag < 0 || flag >= JUMLAH_FLAG) return;
    p->flag[flag >> 3] &= (unsigned char)~(1u << (flag & 7));
}
int punyaFlag(const Player *p, int flag) {
    if (!p || flag < 0 || flag >= JUMLAH_FLAG) return 0;
    return (p->flag[flag >> 3] >> (flag & 7)) & 1;
}

int jalurTier(const Player *p, int jalur) {
    int k, t = 0;
    if (!p || jalur < 0 || jalur >= JUMLAH_JALUR) return 0;
    for (k = 0; k < 3; k++) t += punyaFlag(p, FLG_PEDANG1 + 3 * jalur + k);
    return t;
}

int tambahRamuan(Player *p, int idx, int n) {
    int ruang, masuk;
    if (!p || idx < 0 || idx >= JUMLAH_RAMUAN || n <= 0) return 0;
    if (p->ramuan[idx] < 0) p->ramuan[idx] = 0;
    ruang = RAMUAN_MAKS - p->ramuan[idx];
    masuk = n < ruang ? n : ruang;
    if (masuk < 0) masuk = 0;
    p->ramuan[idx] += masuk;
    return masuk;
}

int tambahBahan(Player *p, int idx, int n) {
    int ruang, masuk;
    if (!p || idx < 0 || idx >= JUMLAH_EQ || n <= 0) return 0;
    if (p->bahan[idx] < 0) p->bahan[idx] = 0;
    ruang = BAHAN_MAKS - p->bahan[idx];
    masuk = n < ruang ? n : ruang;
    if (masuk < 0) masuk = 0;
    p->bahan[idx] += masuk;
    return masuk;
}

int statPenuh(const Player *p, int idx) {
    if (!p || idx < 0 || idx >= JUMLAH_STAT) return 0;
    return p->stat[idx] >= STAT_MAX;
}

#ifndef NO_V53
/* Menu ramuan: hanya jenis yang relevan di konteks ini; stok BARU berkurang bila ada efek nyata (item.c). */
int pakaiRamuan(Player *p, int combat) {
    int idx[JUMLAH_RAMUAN], n = 0, i, k, efek = 0;
    PakaiHasil h;
    for (i = 0; i < JUMLAH_RAMUAN; i++) if (ramuanTampil(p, i, combat)) idx[n++] = i;
    if (n == 0) { printf("Tasmu tidak berisi ramuan yang bisa diminum sekarang.\n"); return 0; }
    for (k = 0; k < n; k++) printf("%d. %s (x%d)\n", k + 1, NAMA_RAMUAN[idx[k]], p->ramuan[idx[k]]);
    printf("%d. Batal\n", n + 1);
    k = bacaAngka(1, n + 1) - 1;
    if (k == n) return 0;
    i = idx[k];
    h = itemPakai(p, i, combat, jalurTier(p, JALUR_AKAR), 0, &efek);
    if (h != PAKAI_OK) { printf("%s\n", pesanPakai(h, i)); return 0; }
    switch (i) {
    case RAMUAN_HEAL:   printf("Kesehatan +%d.\n", efek); break;
    case RAMUAN_DMG:    printf("Seranganmu menguat selama pertarungan ini.\n"); break;
    case RAMUAN_KARMA:  printf("Keberuntunganmu naik sampai akhir hari.\n"); break;
    case RAMUAN_SEGAR:  printf("Tenagamu pulih, Energi +%d.\n", efek); break;
    default:            printf("Pikiranmu tenang kembali, Mental +%d.\n", efek); break;
    }
    gfx_event(GFX_EV_POTION, i, 0);   /* hook animasi (read-only) */
    return 1;
}
#else
int pakaiRamuan(Player *p, int combat) {
    int i;
    for (i = 0; i < JUMLAH_RAMUAN; i++)
        printf("%d. %s (x%d)%s\n", i + 1, NAMA_RAMUAN[i], p->ramuan[i],
               (i == RAMUAN_DMG && !combat) ? " [hanya combat]" : "");
    printf("%d. Batal\n", JUMLAH_RAMUAN + 1);
    i = bacaAngka(1, JUMLAH_RAMUAN + 1) - 1;
    if (i == JUMLAH_RAMUAN) return 0;
    if (p->ramuan[i] <= 0) { printf("Kamu tidak punya ramuan itu.\n"); return 0; }
    if (i == RAMUAN_DMG && !combat) { printf("Hanya bisa dipakai saat combat.\n"); return 0; }
    p->ramuan[i]--;
    if (i == RAMUAN_HEAL) { ubahStat(p, STAT_KESEHATAN, 20); printf("Kesehatan +20.\n"); }
    else if (i == RAMUAN_DMG) { p->buffDmg = 1; printf("Seranganmu menguat selama pertarungan ini.\n"); }
    else { p->buffKarma = 20; printf("Keberuntunganmu naik sampai akhir hari.\n"); }
    gfx_event(GFX_EV_POTION, i, 0);   /* hook animasi (read-only) */
    return 1;
}
#endif
