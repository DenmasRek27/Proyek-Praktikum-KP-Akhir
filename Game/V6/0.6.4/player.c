#include <stdio.h>
#include <string.h>
#include "player.h"
#include "util.h"

const char *NAMA_STAT[JUMLAH_STAT] = { "Kesehatan", "Mental", "Kekayaan", "Reputasi" };
const char *NAMA_RAMUAN[JUMLAH_RAMUAN] = {
    "Ramuan Penyembuh", "Ramuan Kekuatan", "Ramuan Keberuntungan", "Ramuan Penyegar", "Ramuan Penenang" };
const char *NAMA_EQ[JUMLAH_EQ] = { "Pedang", "Baju Zirah", "Amulet Keberuntungan", "Beliung" };
const char *NAMA_BAHAN[JUMLAH_EQ] = { "Bijih Besi", "Bijih Baja", "Batu Permata", "Bijih Tembaga" };
/* Harga dasar ore (dulu 5 untuk semua). Makin langka makin mahal: Permata > Baja > Besi > Tembaga. */
const int HARGA_BAHAN[JUMLAH_EQ] = { 9, 11, 15, 7 };
const char *NAMA_CUACA[JUMLAH_CUACA] = { "CCerah", "Gerimis", "Berkabut", "Berangin", "Dingin menusuk", "Siang yang terik" };
const int HARGA_RAMUAN[JUMLAH_RAMUAN] = { 6, 8, 8, 7, 7 };
const int CUACA_BOBOT[JUMLAH_CUACA] = { 30, 15, 10, 15, 15, 15 };
const int CUACA_HARGA[JUMLAH_CUACA]  = { -5, 0, 5, 0, 10, 5 };
const int CUACA_MOOD[JUMLAH_CUACA]   = {  2, -1, -1, 0, -2, -2 };
const int CUACA_BURUK[JUMLAH_CUACA]  = { 80, 110, 130, 100, 120, 110 };
const int CUACA_BAIK[JUMLAH_CUACA]   = { 120, 100, 90, 100, 80, 90 };
static const int CUACA_BONUS[JUMLAH_CUACA] = { 3, -2, -3, 0, -2, -2 };
/* efek per level 0..3: damage+, damage masuk-, karma+ */
static const int EFEK[JUMLAH_EQ][4] = { {3,5,8,12}, {1,2,3,5}, {5,10,15,25}, {0,0,0,0} };   /* Beliung: efeknya pada hasil tambang (shop.c), bukan pertarungan */

void inisialisasiPlayer(Player *p) {
    int i;
    memset(p, 0, sizeof *p);
    for (i = 0; i < JUMLAH_EQ; i++) p->levelEq[i] = -1;
    p->stat[STAT_KESEHATAN] = 60;
    p->stat[STAT_MENTAL]    = 55;
    p->stat[STAT_KEKAYAAN]  = 18;
    p->stat[STAT_REPUTASI]  = 15;
    p->energiMaks = p->energi = ENERGI_AWAL;
    p->umur = 1;
    p->cuaca = CUACA_CERAH;
}

void resetEnergiHarian(Player *p) {
    p->energiMaks = (p->umur <= UMUR_DEWASA ? ENERGI_AWAL : ENERGI_DEWASA) + p->bonusEnergi;
    p->energi = p->energiMaks;
    p->buffKarma = 0;
}

int pakaiEnergi(Player *p, int biaya) {
    if (biaya <= 0) return 1;
    if (p->energi < biaya) return 0;
    p->energi -= biaya;
    return 1;
}

void ubahStat(Player *p, int idx, int delta) {
    if (idx < 0 || idx >= JUMLAH_STAT) return;
    p->stat[idx] = batasi(p->stat[idx] + delta, STAT_MIN, STAT_MAX);
}
void ubahKarma(Player *p, int delta) {
    p->karma = batasi(p->karma + delta, KARMA_MIN, KARMA_MAX);
    if (p->karma <= KARMA_GELAP) setFlag(p, FLG_TANDA);      /* tanda Buronan langsung, tak bisa dihapus */
}
void tambahJalur(Player *p, int j, int poin) {
    if (j < 0 || j >= JUMLAH_JALUR) return;
    p->jalur[j] = batasi(p->jalur[j] + poin, 0, JALUR_MAKS);
}

void tampilStatus(const Player *p) {
    int i;
    printf("\n--- Umur %d | Energi %d/%d | Karma %d | Ramuan %d/%d/%d/%d/%d ---\n",
           p->umur, p->energi, p->energiMaks, p->karma,
           p->ramuan[0], p->ramuan[1], p->ramuan[2], p->ramuan[3], p->ramuan[4]);
    for (i = 0; i < JUMLAH_STAT; i++) printf("%-10s: %3d/%d\n", NAMA_STAT[i], p->stat[i], STAT_MAX);
    printf("--- Jalur: Pedang %d  Akar %d  Kertas %d  Kantong %d  Langkah %d  Lentera %d ---\n",
           p->jalur[0], p->jalur[1], p->jalur[2], p->jalur[3], p->jalur[4], p->jalur[5]);
}

int efekEq(const Player *p, int eq) {
    if (eq < 0 || eq >= JUMLAH_EQ) return 0;
    return p->levelEq[eq] < 0 ? 0 : EFEK[eq][p->levelEq[eq]];
}
int karmaEfektif(const Player *p) { return p->karma + p->buffKarma + efekEq(p, EQ_AMULET); }
int jalurPoin(const Player *p, int j) { return (j < 0 || j >= JUMLAH_JALUR) ? 0 : p->jalur[j]; }

int tierJalur(const Player *p, int j) {
    int k, t = 0;
    if (j < 0 || j >= JUMLAH_JALUR) return 0;
    for (k = 0; k < 3; k++) t += punyaFlag(p, FLG_PEDANG1 + 3 * j + k);
    return t;
}
int karmaTotal(const Player *p) { return karmaEfektif(p) + 3 * tierJalur(p, JALUR_LENTERA); }
int bonusUmum(const Player *p) {
    int b = CUACA_BONUS[batasi(p->cuaca, 0, JUMLAH_CUACA - 1)];
    if (b < 0 && tierJalur(p, JALUR_LANGKAH) >= 2) b = 0;
    return b + 2 * tierJalur(p, JALUR_KERTAS);
}

/* Tas penuh oleh ramuan yang salah jenis tidak boleh mengunci pemain: satu ramuan boleh dibuang tanpa memakai energi. */
static void buangRamuan(Player *p) {
    int idx[JUMLAH_RAMUAN], n = 0, i, k;
    for (i = 0; i < JUMLAH_RAMUAN; i++) if (p->ramuan[i] > 0) idx[n++] = i;
    if (!n) { printf("Tasku kosong, tak ada yang bisa dibuang.\n"); return; }
    for (k = 0; k < n; k++) printf("%d. Buang %s (x%d)\n", k + 1, NAMA_RAMUAN[idx[k]], p->ramuan[idx[k]]);
    printf("%d. Batal\n", n + 1);
    k = bacaAngka(1, n + 1) - 1;
    if (k == n) return;
    p->ramuan[idx[k]]--;
    printf("Aku membuang satu %s. Tas ramuan %d/%d.\n", NAMA_RAMUAN[idx[k]], ramuanTotal(p), ramuanKapasitas(p));
}

int pakaiRamuan(Player *p, int combat) {
    int i, n;
    for (i = 0; i < JUMLAH_RAMUAN; i++)
        printf("%d. %s (x%d)%s\n", i + 1, NAMA_RAMUAN[i], p->ramuan[i],
               (i == RAMUAN_DMG && !combat) ? " [hanya combat]" : (i == RAMUAN_SEGAR && combat) ? " [di luar combat]" : "");
    if (!combat) printf("%d. Buang ramuan yang tidak kubutuhkan\n", JUMLAH_RAMUAN + 1);
    printf("%d. Batal\n", JUMLAH_RAMUAN + (combat ? 1 : 2));
    i = bacaAngka(1, JUMLAH_RAMUAN + (combat ? 1 : 2)) - 1;
    if (i == JUMLAH_RAMUAN + (combat ? 0 : 1)) return 0;
    if (!combat && i == JUMLAH_RAMUAN) { buangRamuan(p); return 0; }
    if (p->ramuan[i] <= 0) { printf("Aku tidak punya ramuan itu.\n"); return 0; }
    if (i == RAMUAN_DMG && !combat) { printf("Hanya bisa dipakai saat combat.\n"); return 0; }
    if (i == RAMUAN_SEGAR && combat) { printf("Hanya bisa dipakai di luar pertarungan.\n"); return 0; }
    p->ramuan[i]--;
    switch (i) {
    case RAMUAN_HEAL:
        n = 20 + 5 * tierJalur(p, JALUR_AKAR);
        ubahStat(p, STAT_KESEHATAN, n); printf("Aku meneguknya. Kesehatanku +%d.\n", n); break;
    case RAMUAN_DMG:
        p->buffDmg = 1; printf("Aku meneguknya. Seranganku menguat selama pertarungan ini.\n"); break;
    case RAMUAN_KARMA:
        p->buffKarma = 10; printf("Aku meneguknya. Keberuntunganku naik sampai akhir hari.\n"); break;
    case RAMUAN_SEGAR:
        n = p->energiMaks - p->energi; if (n > 2) n = 2;
        p->energi += n; printf("Aku meneguknya. Tenagaku pulih (energi +%d).\n", n); break;
    default:
        ubahStat(p, STAT_MENTAL, 20); printf("Aku meneguknya. Pikiranku tenang (Mental +20).\n"); break;
    }
    gfx_event(GFX_EV_POTION, i, 0);
    return 1;
}

void segarkanFlag(Player *p) {
    if (p->stat[STAT_KESEHATAN] <= 30) setFlag(p, FLG_LUKA_BERAT);
    else if (p->stat[STAT_KESEHATAN] >= 55) clearFlag(p, FLG_LUKA_BERAT);
    if (p->stat[STAT_REPUTASI] >= 60) setFlag(p, FLG_TENAR);
    else if (p->stat[STAT_REPUTASI] <= 40) clearFlag(p, FLG_TENAR);
    if (p->karma > KARMA_BAIK) setFlag(p, FLG_BAIK); else clearFlag(p, FLG_BAIK);
    if (p->karma > KARMA_BERKAH) setFlag(p, FLG_BERKAH); else clearFlag(p, FLG_BERKAH);
    if (p->karma <= KARMA_BURUK) setFlag(p, FLG_BURUK); else clearFlag(p, FLG_BURUK);
    if (p->karma <= KARMA_GELAP) { setFlag(p, FLG_KEJAM); setFlag(p, FLG_TANDA); } else clearFlag(p, FLG_KEJAM);
}

void setFlag(Player *p, int f) { if (f >= 0 && f < JUMLAH_FLAG) p->flag[f >> 3] |= (unsigned char)(1u << (f & 7)); }
void clearFlag(Player *p, int f) { if (f >= 0 && f < JUMLAH_FLAG) p->flag[f >> 3] &= (unsigned char)~(1u << (f & 7)); }
int punyaFlag(const Player *p, int f) { return (f < 0 || f >= JUMLAH_FLAG) ? 0 : (p->flag[f >> 3] >> (f & 7)) & 1; }

/* ---------------- V6.1: tas ramuan, cuaca, kekurangan jalur ---------------- */
int ramuanTotal(const Player *p) {
    int i, t = 0;
    for (i = 0; i < JUMLAH_RAMUAN; i++) t += p->ramuan[i] > 0 ? p->ramuan[i] : 0;
    return t;
}
int ramuanKapasitas(const Player *p) { return punyaFlag(p, FLG_TAS) ? RAMUAN_KAP_TAS : RAMUAN_KAP_DASAR; }
int tambahRamuan(Player *p, int idx, int n) {
    int ruang, masuk;
    if (idx < 0 || idx >= JUMLAH_RAMUAN || n <= 0) return 0;
    ruang = ramuanKapasitas(p) - ramuanTotal(p);
    masuk = n < ruang ? n : ruang;
    if (masuk < 0) masuk = 0;
    p->ramuan[idx] += masuk;
    return masuk;
}

int moodWarga(const Player *p) {
    return CUACA_MOOD[batasi(p->cuaca, 0, JUMLAH_CUACA - 1)] - (tierJalur(p, JALUR_KANTONG) >= 3 ? 1 : 0);
}
int pctBuruk(const Player *p) { return CUACA_BURUK[batasi(p->cuaca, 0, JUMLAH_CUACA - 1)]; }
int pctBaik(const Player *p)  { return CUACA_BAIK[batasi(p->cuaca, 0, JUMLAH_CUACA - 1)]; }

int dendaDmg(const Player *p) { return (tierJalur(p, JALUR_AKAR) >= 2) + (tierJalur(p, JALUR_LENTERA) >= 2); }
int dendaMentalTahunan(const Player *p) { return tierJalur(p, JALUR_PEDANG) >= 2; }
int dendaPulih(const Player *p) { return (tierJalur(p, JALUR_KERTAS) >= 2) + (tierJalur(p, JALUR_TAMBANG) >= 2); }   /* Tambang: paru-paru berdebu */
int dendaBiayaHidup(const Player *p) { return tierJalur(p, JALUR_LANGKAH) >= 2; }

/* Persentase harga beli (harga toko saat itu) yang dibayar toko saat pemain menjual barang: 50%.
 * Bila syarat diskon karma (reputasi baik) terpenuhi, naik jadi 80%: persentase ini dari harga beli yang SUDAH
 * didiskon, jadi 70% saja malah membayar lebih sedikit daripada pemain tanpa reputasi (0,7 x 0,7 < 0,5). */
int persenJualDasar(const Player *p) { return 50 + (p->karma > KARMA_DISKON ? 30 : 0); }
/* Khusus ore: jalur Tambang menambah +5% di tingkat 1 dan +5% di tingkat 3 (maks 90%, tetap di bawah harga beli). Tingkat 2: +1 ore tiap aksi menambang. */
int persenJualOre(const Player *p) { return persenJualDasar(p) + 5 * (tierJalur(p, JALUR_TAMBANG) >= 1) + 5 * (tierJalur(p, JALUR_TAMBANG) >= 3); }
int bonusOreTambang(const Player *p) { return tierJalur(p, JALUR_TAMBANG) >= 2; }
