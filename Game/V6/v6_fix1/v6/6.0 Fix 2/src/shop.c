#include <stdio.h>
#include "shop.h"
#include "util.h"

#define HARGA_BAHAN 5
#define HARGA_MEMBERSHIP 40
#define HARGA_RAKIT 10
#define BAHAN_PER_EQ 3
#define MENU_MEMBERSHIP (JUMLAH_RAMUAN + JUMLAH_EQ + 1)
#define MENU_KELUAR (MENU_MEMBERSHIP + 1)

int g_diskonKeliling = 0;
static const int HARGA_UPGRADE[3] = { 15, 30, 50 };

/* Kantong menurunkan harga; karma baik diskon 15%, karma buruk harga naik 25%. */
int hargaToko(const Player *p, int dasar) {
    int h = dasar - tierJalur(p, JALUR_KANTONG), pct = 0;
    if (h < 1) h = 1;
    if (p->karma >= KARMA_BAIK) pct -= 15; else if (p->karma <= KARMA_BURUK) pct += 25;
    pct -= g_diskonKeliling;
    h = (h * (100 + pct) + 50) / 100;
    return h < 1 ? 1 : h;
}

/* Emas pas boleh dibelanjakan (bug V5.2: <=). */
static int bayar(Player *p, int harga) {
    if (p->stat[STAT_KEKAYAAN] < harga) { printf("Emasku tidak cukup.\n"); return 0; }
    ubahStat(p, STAT_KEKAYAAN, -harga);
    return 1;
}

void bukaToko(Player *p) {
    int i, n;
    while (1) {
        printf("\n[Toko] Emas: %d%s\n", p->stat[STAT_KEKAYAAN], g_diskonKeliling ? "  (diskon pedagang keliling)" : "");
        for (i = 0; i < JUMLAH_RAMUAN; i++)
            printf("%d. %s - %d g (punya %d)\n", i + 1, NAMA_RAMUAN[i], hargaToko(p, HARGA_RAMUAN[i]), p->ramuan[i]);
        for (i = 0; i < JUMLAH_EQ; i++)
            printf("%d. %s - %d g (punya %d)\n", JUMLAH_RAMUAN + i + 1, NAMA_BAHAN[i], hargaToko(p, HARGA_BAHAN), p->bahan[i]);
        printf("%d. Membership Pelatihan (energi +%d) - %d g%s\n", MENU_MEMBERSHIP, BONUS_MEMBERSHIP, HARGA_MEMBERSHIP,
               p->bonusEnergi ? " [dimiliki]" : "");
        printf("%d. Keluar\n", MENU_KELUAR);
        n = bacaAngka(1, MENU_KELUAR);
        if (n == MENU_KELUAR) return;
        if (n <= JUMLAH_RAMUAN) {
            if (bayar(p, hargaToko(p, HARGA_RAMUAN[n - 1]))) { p->ramuan[n - 1]++; printf("Aku membeli %s.\n", NAMA_RAMUAN[n - 1]); }
        } else if (n < MENU_MEMBERSHIP) {
            i = n - JUMLAH_RAMUAN - 1;
            if (bayar(p, hargaToko(p, HARGA_BAHAN))) { p->bahan[i]++; printf("Aku membeli %s.\n", NAMA_BAHAN[i]); }
        } else if (p->bonusEnergi) {
            printf("Aku sudah menjadi anggota.\n");
        } else if (bayar(p, HARGA_MEMBERSHIP)) {
            p->bonusEnergi = BONUS_MEMBERSHIP;
            printf("Aku resmi anggota pelatihan. Energi harianku naik mulai besok.\n");
        }
    }
}

void bukaPandaiBesi(Player *p) {
    int i, n, lv;
    while (1) {
        printf("\n[Pandai Besi] Emas: %d\n", p->stat[STAT_KEKAYAAN]);
        for (i = 0; i < JUMLAH_EQ; i++) {
            lv = p->levelEq[i];
            if (lv < 0) printf("%d. Rakit %s (butuh %d %s, punya %d) - %d g\n", i + 1, NAMA_EQ[i], BAHAN_PER_EQ, NAMA_BAHAN[i], p->bahan[i], HARGA_RAKIT);
            else if (lv < 3) printf("%d. Tingkatkan %s Lv%d ke Lv%d - %d g\n", i + 1, NAMA_EQ[i], lv, lv + 1, HARGA_UPGRADE[lv]);
            else printf("%d. %s (Lv3, maksimal)\n", i + 1, NAMA_EQ[i]);
        }
        printf("%d. Keluar\n", JUMLAH_EQ + 1);
        n = bacaAngka(1, JUMLAH_EQ + 1);
        if (n > JUMLAH_EQ) return;
        i = n - 1; lv = p->levelEq[i];
        if (lv < 0) {
            if (p->bahan[i] < BAHAN_PER_EQ) printf("Bahanku kurang.\n");
            else if (bayar(p, HARGA_RAKIT)) { p->bahan[i] -= BAHAN_PER_EQ; p->levelEq[i] = 0; printf("%s selesai dirakit!\n", NAMA_EQ[i]); }
        } else if (lv < 3) {
            if (bayar(p, HARGA_UPGRADE[lv])) { p->levelEq[i]++; printf("%s naik ke Lv%d!\n", NAMA_EQ[i], p->levelEq[i]); }
        } else printf("%s sudah level maksimal.\n", NAMA_EQ[i]);
    }
}
