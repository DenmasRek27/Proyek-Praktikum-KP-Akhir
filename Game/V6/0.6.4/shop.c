#include <stdio.h>
#include "shop.h"
#include "util.h"
#include "chronicle.h"
#include "combat.h"

#define HARGA_MEMBERSHIP 40
#define HARGA_RAKIT 12
#define MENU_MEMBERSHIP (JUMLAH_RAMUAN + JUMLAH_EQ + 1)
#define MENU_TAS (MENU_MEMBERSHIP + 1)
#define MENU_JUAL (MENU_TAS + 1)
#define MENU_KELUAR (MENU_JUAL + 1)
#define DISKON_JALUR_MAKS 20     /* tingkat Kantong (5% tiap tingkat) + Kawan Pasar (5%) */
#define DISKON_TOTAL_MAKS 60

int g_diskonKeliling = 0;
static const int HARGA_UPGRADE[3] = { 15, 30, 50 };
/* Ore yang dibutuhkan (selain emas) untuk merakit dan menaikkan tiap perlengkapan. Sengaja dibuat mahal:
 * satu perlengkapan Lv3 memakan puluhan ore, jadi pemain perlu menambang, bukan sekadar membeli. */
static const int RAKIT_ORE[JUMLAH_EQ] = { 4, 4, 4, 3 };
static const int UPGRADE_ORE[JUMLAH_EQ][3] = { {5, 8, 12}, {5, 8, 12}, {4, 7, 10}, {4, 7, 10} };

/* Kenaikan harga (karma buruk, cuaca) dan diskon (karma baik, jalur, pedagang keliling) dijumlah
 * masing-masing, lalu: harga = dasar * (1 + kenaikan) * (1 - diskon). Karma 30% + jalur 20% = 50% pas. */
int diskonJalur(const Player *p) {
    int d = 5 * tierJalur(p, JALUR_KANTONG) + (punyaFlag(p, FLG_KAWAN_PASAR) ? 5 : 0);
    return d > DISKON_JALUR_MAKS ? DISKON_JALUR_MAKS : d;
}
int diskonTotal(const Player *p) {
    int d = (p->karma > KARMA_DISKON ? DISKON_KARMA_PCT : 0) + diskonJalur(p) + g_diskonKeliling;
    return d > DISKON_TOTAL_MAKS ? DISKON_TOTAL_MAKS : d;
}
int kenaikanHarga(const Player *p) {
    return (p->karma <= KARMA_BURUK ? NAIK_KARMA_PCT : 0) + CUACA_HARGA[batasi(p->cuaca, 0, JUMLAH_CUACA - 1)];
}
int hargaToko(const Player *p, int dasar) {
    long h = (long)dasar * (100 + kenaikanHarga(p)) * (100 - diskonTotal(p));
    h = (h + 5000) / 10000;
    return h < 1 ? 1 : (int)h;
}

/* Emas pas boleh dibelanjakan (bug V5.2: <=). */
static int bayar(Player *p, int harga) {
    if (p->stat[STAT_KEKAYAAN] < harga) { printf("Emasku tidak cukup.\n"); return 0; }
    ubahStat(p, STAT_KEKAYAAN, -harga);
    return 1;
}

/* Harga jual = harga BELI toko saat itu (sudah termasuk cuaca, karma, diskon jalur) x persen jual (50%, 70% bila reputasi baik).
 * Selalu di bawah harga beli di toko yang sama, jadi tidak ada untung dari bolak-balik. */
static int jualDari(const Player *p, int hargaBeli, int persen) {
    long h = (long)hargaToko(p, hargaBeli) * persen / 100;
    return h < 1 ? 1 : (int)h;
}
int hargaJualOre(const Player *p, int ore) { return jualDari(p, HARGA_BAHAN[ore], persenJualOre(p)); }
int hargaJualRamuan(const Player *p, int ramuan) { return jualDari(p, HARGA_RAMUAN[ramuan], persenJualDasar(p)); }

/* Barang yang bisa dijual: indeks 0..JUMLAH_RAMUAN-1 = ramuan, sisanya = ore. */
#define JUMLAH_JUAL (JUMLAH_RAMUAN + JUMLAH_EQ)
static const char *namaJual(int k) { return k < JUMLAH_RAMUAN ? NAMA_RAMUAN[k] : NAMA_BAHAN[k - JUMLAH_RAMUAN]; }
static int punyaJual(const Player *p, int k) { return k < JUMLAH_RAMUAN ? p->ramuan[k] : p->bahan[k - JUMLAH_RAMUAN]; }
static int hargaJual(const Player *p, int k) { return k < JUMLAH_RAMUAN ? hargaJualRamuan(p, k) : hargaJualOre(p, k - JUMLAH_RAMUAN); }
static void kurangiJual(Player *p, int k, int n) { if (k < JUMLAH_RAMUAN) p->ramuan[k] -= n; else p->bahan[k - JUMLAH_RAMUAN] -= n; }

/* Hanya di toko. Pedagang keliling tidak menerima penjualan (ia hanya menjual, dengan diskon). */
static void jualBarang(Player *p) {
    int k, n, jml, maks;
    if (g_diskonKeliling) { printf("Pedagang keliling hanya menjual, ia tidak membeli ramuan maupun ore.\n"); return; }
    while (1) {
        printf("\n[Jual Barang] Emas: %d/%d (batas dompet) | Dibayar %d%% dari harga beli (ore %d%%)\n", p->stat[STAT_KEKAYAAN], STAT_MAX,
               persenJualDasar(p), persenJualOre(p));
        for (k = 0; k < JUMLAH_JUAL; k++)
            printf("%d. %s (punya %d) - %d g per buah\n", k + 1, namaJual(k), punyaJual(p, k), hargaJual(p, k));
        printf("%d. Selesai\n", JUMLAH_JUAL + 1);
        n = bacaAngka(1, JUMLAH_JUAL + 1);
        if (n > JUMLAH_JUAL) return;
        k = n - 1;
        if (punyaJual(p, k) <= 0) { printf("Aku tidak punya %s.\n", namaJual(k)); continue; }
        maks = (STAT_MAX - p->stat[STAT_KEKAYAAN]) / hargaJual(p, k);     /* dompet tidak boleh melebihi batas */
        if (maks <= 0) { printf("Dompetku sudah penuh, emas tidak akan muat.\n"); continue; }
        printf("1. Jual 1\n2. Jual semua yang muat (maks %d)\n3. Batal\n", maks < punyaJual(p, k) ? maks : punyaJual(p, k));
        n = bacaAngka(1, 3);
        if (n == 3) continue;
        jml = n == 1 ? 1 : punyaJual(p, k);
        if (jml > punyaJual(p, k)) jml = punyaJual(p, k);
        if (jml > maks) jml = maks;
        kurangiJual(p, k, jml);
        ubahStat(p, STAT_KEKAYAAN, jml * hargaJual(p, k));
        printf("Aku menjual %d %s dan menerima %d emas.\n", jml, namaJual(k), jml * hargaJual(p, k));
        catat("Aku menjual %d %s di toko.", jml, namaJual(k));
    }
}

void bukaToko(Player *p) {
    int i, n;
    while (1) {
        printf("\n[Toko] Emas: %d | Tas ramuan %d/%d%s\n", p->stat[STAT_KEKAYAAN], ramuanTotal(p), ramuanKapasitas(p),
               g_diskonKeliling ? "  (pedagang keliling)" : "");
        if (diskonTotal(p) || kenaikanHarga(p))
            printf("Harga: diskon %d%%, kenaikan %+d%% (cuaca/karma).\n", diskonTotal(p), kenaikanHarga(p));
        for (i = 0; i < JUMLAH_RAMUAN; i++)
            printf("%d. %s - %d g (punya %d)\n", i + 1, NAMA_RAMUAN[i], hargaToko(p, HARGA_RAMUAN[i]), p->ramuan[i]);
        for (i = 0; i < JUMLAH_EQ; i++)
            printf("%d. %s - %d g (punya %d)\n", JUMLAH_RAMUAN + i + 1, NAMA_BAHAN[i], hargaToko(p, HARGA_BAHAN[i]), p->bahan[i]);
        printf("%d. Membership Pelatihan (energi +%d) - %d g%s\n", MENU_MEMBERSHIP, BONUS_MEMBERSHIP, HARGA_MEMBERSHIP,
               p->bonusEnergi ? " [dimiliki]" : "");
        printf("%d. Tas Besar (muat %d ramuan) - %d g%s\n", MENU_TAS, RAMUAN_KAP_TAS, hargaToko(p, HARGA_TAS),
               punyaFlag(p, FLG_TAS) ? " [dimiliki]" : "");
        if (g_diskonKeliling) printf("%d. Jual ramuan/ore [pedagang keliling tidak membeli]\n", MENU_JUAL);
        else printf("%d. Jual ramuan/ore (dibayar %d%% dari harga beli, ore %d%%)\n", MENU_JUAL, persenJualDasar(p), persenJualOre(p));
        printf("%d. Keluar\n", MENU_KELUAR);
        n = bacaAngka(1, MENU_KELUAR);
        if (n == MENU_KELUAR) return;
        if (n == MENU_JUAL) { jualBarang(p); continue; }
        if (n == MENU_TAS) {
            if (punyaFlag(p, FLG_TAS)) printf("Aku sudah punya tas besar.\n");
            else if (bayar(p, hargaToko(p, HARGA_TAS))) { setFlag(p, FLG_TAS); printf("Aku membeli tas besar. Kini muat %d ramuan.\n", RAMUAN_KAP_TAS); catat("Aku membeli tas besar. Kini muat %d ramuan.", RAMUAN_KAP_TAS); }
        } else if (n <= JUMLAH_RAMUAN) {
            if (ramuanTotal(p) >= ramuanKapasitas(p)) printf("Tas ramuanku sudah penuh (%d).\n", ramuanKapasitas(p));
            else if (bayar(p, hargaToko(p, HARGA_RAMUAN[n - 1]))) { tambahRamuan(p, n - 1, 1); printf("Aku membeli %s.\n", NAMA_RAMUAN[n - 1]); }
        } else if (n < MENU_MEMBERSHIP) {
            i = n - JUMLAH_RAMUAN - 1;
            if (bayar(p, hargaToko(p, HARGA_BAHAN[i]))) { p->bahan[i]++; printf("Aku membeli %s.\n", NAMA_BAHAN[i]); }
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
            if (lv < 0) printf("%d. Rakit %s (butuh %d %s, punya %d) - %d g\n", i + 1, NAMA_EQ[i], RAKIT_ORE[i], NAMA_BAHAN[i], p->bahan[i], hargaToko(p, HARGA_RAKIT));
            else if (lv < 3) printf("%d. Tingkatkan %s Lv%d ke Lv%d (butuh %d %s, punya %d) - %d g\n", i + 1, NAMA_EQ[i], lv, lv + 1,
                                    UPGRADE_ORE[i][lv], NAMA_BAHAN[i], p->bahan[i], hargaToko(p, HARGA_UPGRADE[lv]));
            else printf("%d. %s (Lv3, maksimal)\n", i + 1, NAMA_EQ[i]);
        }
        printf("%d. Keluar\n", JUMLAH_EQ + 1);
        n = bacaAngka(1, JUMLAH_EQ + 1);
        if (n > JUMLAH_EQ) return;
        i = n - 1; lv = p->levelEq[i];
        if (lv < 0) {
            if (p->bahan[i] < RAKIT_ORE[i]) printf("Bahanku kurang: butuh %d %s.\n", RAKIT_ORE[i], NAMA_BAHAN[i]);
            else if (bayar(p, hargaToko(p, HARGA_RAKIT))) { p->bahan[i] -= RAKIT_ORE[i]; p->levelEq[i] = 0; printf("%s selesai dirakit!\n", NAMA_EQ[i]); }
        } else if (lv < 3) {
            if (p->bahan[i] < UPGRADE_ORE[i][lv]) printf("Bahanku kurang: butuh %d %s.\n", UPGRADE_ORE[i][lv], NAMA_BAHAN[i]);
            else if (bayar(p, hargaToko(p, HARGA_UPGRADE[lv]))) { p->bahan[i] -= UPGRADE_ORE[i][lv]; p->levelEq[i]++; printf("%s naik ke Lv%d!\n", NAMA_EQ[i], p->levelEq[i]); }
        } else printf("%s sudah level maksimal.\n", NAMA_EQ[i]);
    }
}

/* ---------- Tambang ---------- */
enum { TB_AMAN, TB_DALAM, TB_PENUH, JUMLAH_TB };
static const char *NAMA_TB[JUMLAH_TB] = { "Cari dengan aman", "Cari mendalam", "Cari penuh" };
static const char *KET_TB[JUMLAH_TB]  = { "ore sedikit", "ore lumayan", "ore banyak" };
static const int ENERGI_TB[JUMLAH_TB] = { 1, 2, 2 };
static const int POIN_TB[JUMLAH_TB]   = { 1, 2, 3 };       /* poin Jalur Tambang */
static const int MUSUH_TB[JUMLAH_TB]  = { 0, 35, 55 };     /* % bertemu musuh: 0 / sedang / tinggi */
/* Ore per aksi menurut tingkat Beliung: indeks 0 = tangan kosong (0..2 ore), 1..4 = Beliung Lv0..Lv3 (Lv3 hingga 2..6). */
static const int HASIL_TB[JUMLAH_TB][5][2] = {
    { {0, 1}, {1, 2}, {1, 3}, {2, 3}, {2, 4} },
    { {0, 2}, {1, 3}, {2, 4}, {2, 5}, {3, 5} },
    { {1, 2}, {2, 3}, {2, 5}, {3, 5}, {4, 6} }
};
/* Peluang jenis ore (urutan NAMA_BAHAN: Besi, Baja, Permata, Tembaga). Makin dalam makin banyak ore langka. */
static const int BOBOT_TB[JUMLAH_TB][JUMLAH_EQ] = { {30, 10, 5, 55}, {30, 25, 15, 30}, {25, 30, 30, 15} };

static void tampilOre(const Player *p) {
    int i;
    printf("Ore:");
    for (i = 0; i < JUMLAH_EQ; i++) printf(" %s %d%s", NAMA_BAHAN[i], p->bahan[i], i + 1 < JUMLAH_EQ ? "," : "");
    printf("\n");
}

static int jenisOre(int mode) {
    int tot = 0, r, i;
    for (i = 0; i < JUMLAH_EQ; i++) tot += BOBOT_TB[mode][i];
    r = acak(1, tot);
    for (i = 0; i < JUMLAH_EQ; i++) if ((r -= BOBOT_TB[mode][i]) <= 0) return i;
    return 0;
}

/* Satu aksi menambang. Return 1 = tetap di tambang, 0 = harus keluar (kalah, kabur, atau tumbang). */
static int menambang(Player *p, int mode) {
    static const char *CERITA[JUMLAH_TB] = {
        "Aku menyusuri dinding tambang yang sudah dilubangi orang lain, mencari bijih yang terlewat.",
        "Aku masuk lebih jauh ke lorong yang bahkan penambang tua enggan melewatinya.",
        "Aku menggali sampai ke jantung tambang, menyerahkan seluruh tenagaku pada satu urat bijih."
    };
    int lv = p->levelEq[EQ_BELIUNG] + 1, n, i, got[JUMLAH_EQ] = {0}, k, ada = 0;
    if (p->energi < ENERGI_TB[mode]) { printf("Tenagaku tidak cukup untuk ini (butuh %d).\n", ENERGI_TB[mode]); return 1; }
    if (p->stat[STAT_MENTAL] <= MENTAL_TAMBANG) {
        printf("Pikiranku terlalu penat. Satu ayunan lagi dan aku akan kehilangan akal. Aku harus keluar dari tambang.\n");
        return 0;
    }
    pakaiEnergi(p, ENERGI_TB[mode]);
    ubahStat(p, STAT_MENTAL, -MENTAL_TAMBANG);
    tambahJalur(p, JALUR_TAMBANG, POIN_TB[mode]);
    printf("\n%s\n[Mental -%d, Jalur Tambang +%d]\n", CERITA[mode], MENTAL_TAMBANG, POIN_TB[mode]);
    if (MUSUH_TB[mode] && peluang(MUSUH_TB[mode])) {
        if (!mulaiEncounterTambang(p, mode == TB_DALAM ? 1 : 2)) return 0;
        printf("Musuhnya tumbang. Aku mengatur napas dan kembali menggali.\n");
    }
    n = acak(HASIL_TB[mode][lv][0], HASIL_TB[mode][lv][1]) + bonusOreTambang(p);
    for (i = 0; i < n; i++) { k = jenisOre(mode); got[k]++; p->bahan[k]++; }
    if (n <= 0) printf("Tanganku hanya menemukan batu kosong.\n");
    else {
        printf("Aku mendapat:");
        for (i = 0; i < JUMLAH_EQ; i++) if (got[i]) { printf("%s %d %s", ada ? "," : "", got[i], NAMA_BAHAN[i]); ada = 1; }
        printf(".\n");
    }
    catat("Aku menambang (%s) dan membawa %d ore.", NAMA_TB[mode], n);
    return 1;
}

static const char *labelBeliung(int lv) {
    static const char *T[4] = { "Beliung Lv0", "Beliung Lv1", "Beliung Lv2", "Beliung Lv3" };
    return T[lv < 0 ? 0 : lv > 3 ? 3 : lv];
}

void bukaTambang(Player *p) {
    int i, n, lv;
    printf("\nAku berjalan ke mulut tambang. Udara di dalamnya dingin dan berbau logam.\n");
    catat("Aku pergi ke tambang.");
    while (p->stat[STAT_KESEHATAN] > 0) {
        lv = p->levelEq[EQ_BELIUNG];
        printf("\n[Tambang] Tenaga %d | Mental %d | %s\n", p->energi, p->stat[STAT_MENTAL],
               lv < 0 ? "Tangan kosong" : labelBeliung(lv));
        tampilOre(p);
        for (i = 0; i < JUMLAH_TB; i++)
            printf("%d. %s (Energi %d, Mental -%d): %s %d-%d%s\n", i + 1, NAMA_TB[i], ENERGI_TB[i], MENTAL_TAMBANG, KET_TB[i],
                   HASIL_TB[i][lv + 1][0] + bonusOreTambang(p), HASIL_TB[i][lv + 1][1] + bonusOreTambang(p),
                   MUSUH_TB[i] ? (i == TB_DALAM ? ", mungkin bertemu musuh sedang" : ", mungkin bertemu musuh tinggi") : "");
        printf("%d. Keluar dari tambang\n", JUMLAH_TB + 1);
        n = bacaAngka(1, JUMLAH_TB + 1);
        if (n > JUMLAH_TB) { printf("Aku keluar dari tambang dengan debu di sekujur tubuh.\n"); return; }
        if (!menambang(p, n - 1)) return;
        if (p->energi <= 0) { printf("Tenagaku habis. Aku keluar dari tambang.\n"); return; }
    }
}
