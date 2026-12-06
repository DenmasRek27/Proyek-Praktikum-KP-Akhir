/* Uji aturan 0.6.1. Build: gcc -I.. -o t tests/test_061.c <modul inti>  (tanpa -DGFX) */
#include <stdio.h>
#include <string.h>
#include "player.h"
#include "shop.h"
#include "ending.h"

static int gagal = 0, total = 0;
#define CEK(c, ...) do { total++; if (!(c)) { gagal++; printf("GAGAL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static Player baru(void) { Player p; inisialisasiPlayer(&p); p.cuaca = CUACA_BERANGIN; return p; }
static void tier(Player *p, int j, int t) { int k; for (k = 0; k < t; k++) setFlag(p, FLG_PEDANG1 + 3 * j + k); }

int main(void) {
    Player p; int i;

    /* --- harga: karma 30% + jalur 20% = 50% pas (aditif) --- */
    p = baru(); p.karma = 41; tier(&p, JALUR_KANTONG, 3); setFlag(&p, FLG_KAWAN_PASAR);
    CEK(diskonJalur(&p) == 20, "diskon jalur maks 20, dapat %d", diskonJalur(&p));
    CEK(diskonTotal(&p) == 50, "karma 30 + jalur 20 = 50, dapat %d", diskonTotal(&p));
    CEK(hargaToko(&p, 100) == 50, "harga 100 -> 50, dapat %d", hargaToko(&p, 100));
    /* ambang karma diskon memakai ">" */
    p.karma = 40; CEK(diskonTotal(&p) == 20, "karma 40 belum diskon, total %d", diskonTotal(&p));
    p.karma = 41; CEK(diskonTotal(&p) == 50, "karma 41 diskon");
    /* pedagang keliling: batas total 60 */
    g_diskonKeliling = DISKON_PEDAGANG_PCT;
    CEK(diskonTotal(&p) == 60, "batas total 60, dapat %d", diskonTotal(&p));
    CEK(hargaToko(&p, 100) == 40, "harga 100 -> 40 (batas), dapat %d", hargaToko(&p, 100));
    p = baru(); CEK(hargaToko(&p, 100) == 70, "pedagang saja: 100 -> 70, dapat %d", hargaToko(&p, 100));
    g_diskonKeliling = 0;

    /* --- kenaikan harga: karma <= -20 (+25%) dan cuaca --- */
    p = baru(); p.karma = -19; CEK(kenaikanHarga(&p) == 0, "karma -19 tak naik");
    p.karma = -20; CEK(kenaikanHarga(&p) == 25 && hargaToko(&p, 100) == 125, "karma -20: +25%%, dapat %d", hargaToko(&p, 100));
    p.cuaca = CUACA_DINGIN; CEK(hargaToko(&p, 100) == 135, "karma -20 + dingin: 135, dapat %d", hargaToko(&p, 100));
    p = baru(); p.cuaca = CUACA_CERAH; CEK(hargaToko(&p, 100) == 95, "cerah -5%%");
    p = baru(); CEK(hargaToko(&p, 1) >= 1, "harga minimal 1");
    p = baru(); p.karma = 41; p.cuaca = CUACA_CERAH; CEK(hargaToko(&p, 1) >= 1, "harga minimal 1 (diskon besar)");

    /* --- tas ramuan: 10 gabungan, Tas Besar 25 --- */
    p = baru();
    CEK(ramuanKapasitas(&p) == 10, "kapasitas dasar 10");
    CEK(tambahRamuan(&p, RAMUAN_HEAL, 6) == 6, "masuk 6");
    CEK(tambahRamuan(&p, RAMUAN_SEGAR, 6) == 4, "sisa ruang 4 (gabungan)");
    CEK(tambahRamuan(&p, RAMUAN_DMG, 1) == 0, "penuh: 0 masuk");
    CEK(ramuanTotal(&p) == 10, "total 10, dapat %d", ramuanTotal(&p));
    setFlag(&p, FLG_TAS);
    CEK(ramuanKapasitas(&p) == 25, "kapasitas tas besar 25");
    CEK(tambahRamuan(&p, RAMUAN_DMG, 99) == 15, "tas besar: 15 ruang lagi");
    CEK(tambahRamuan(&p, 99, 1) == 0 && tambahRamuan(&p, 0, 0) == 0, "indeks/jumlah tak valid ditolak");

    /* --- ambang karma --- */
    p = baru();
    p.karma = 15; segarkanFlag(&p); CEK(!punyaFlag(&p, FLG_BAIK), "karma 15 belum BAIK");
    p.karma = 16; segarkanFlag(&p); CEK(punyaFlag(&p, FLG_BAIK) && !punyaFlag(&p, FLG_BERKAH), "karma 16 BAIK saja");
    p.karma = 30; segarkanFlag(&p); CEK(!punyaFlag(&p, FLG_BERKAH), "karma 30 belum BERKAH");
    p.karma = 31; segarkanFlag(&p); CEK(punyaFlag(&p, FLG_BERKAH), "karma 31 BERKAH");
    p.karma = -19; segarkanFlag(&p); CEK(!punyaFlag(&p, FLG_BURUK), "karma -19 netral");
    p.karma = -20; segarkanFlag(&p); CEK(punyaFlag(&p, FLG_BURUK), "karma -20 BURUK");
    p.karma = -34; segarkanFlag(&p); CEK(!punyaFlag(&p, FLG_KEJAM) && !punyaFlag(&p, FLG_TANDA), "karma -34 belum gelap");
    p.karma = -35; segarkanFlag(&p); CEK(punyaFlag(&p, FLG_KEJAM) && punyaFlag(&p, FLG_TANDA), "karma -35 gelap + tanda");

    /* --- tanda Buronan permanen --- */
    p = baru(); ubahKarma(&p, -36);
    CEK(punyaFlag(&p, FLG_TANDA), "ubahKarma langsung memberi tanda");
    ubahKarma(&p, 100); segarkanFlag(&p);
    CEK(p.karma == KARMA_MAX && punyaFlag(&p, FLG_TANDA) && !punyaFlag(&p, FLG_KEJAM), "tanda tak hilang, kejadian gelap berhenti");
    p.umur = 106; for (i = 0; i < JUMLAH_STAT; i++) p.stat[i] = 90;
    CEK(cekMenang(&p) == ENDING_BURONAN, "ending Buronan walau karma kini tinggi");
    p = baru(); p.umur = 106; for (i = 0; i < JUMLAH_STAT; i++) p.stat[i] = 90;
    CEK(cekMenang(&p) != ENDING_BURONAN, "tanpa tanda bukan Buronan");

    /* --- keramahan cuaca dan denda jalur --- */
    p = baru(); p.cuaca = CUACA_CERAH; CEK(moodWarga(&p) == 2, "cerah mood +2");
    p.cuaca = CUACA_DINGIN; CEK(moodWarga(&p) == -2, "dingin mood -2");
    tier(&p, JALUR_KANTONG, 3); CEK(moodWarga(&p) == -3, "Kantong 3 mood -1 lagi");
    p = baru(); tier(&p, JALUR_AKAR, 1);
    CEK(dendaDmg(&p) == 0, "tingkat 1 tanpa denda");
    tier(&p, JALUR_AKAR, 2); tier(&p, JALUR_LENTERA, 2);
    CEK(dendaDmg(&p) == 2, "Akar2 + Lentera2 = -2 damage");
    p = baru(); tier(&p, JALUR_PEDANG, 2); tier(&p, JALUR_KERTAS, 2); tier(&p, JALUR_LANGKAH, 2);
    CEK(dendaMentalTahunan(&p) == 1 && dendaPulih(&p) == 1 && dendaBiayaHidup(&p) == 1, "denda tahunan tingkat 2");

    printf("%d pengecekan, %d gagal\n", total, gagal);
    return gagal != 0;
}
