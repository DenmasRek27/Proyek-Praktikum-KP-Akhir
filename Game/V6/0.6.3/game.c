#include <stdio.h>
#include "game.h"
#include "player.h"
#include "action.h"
#include "ending.h"
#include "combat.h"
#include "util.h"
#include "chronicle.h"

#define HARI_AKSI 3
#define HARI_ACAK 2
#define PEMULIHAN_TAHUNAN 5
#define KELAPARAN_KES 6
#define KELAPARAN_MEN 3

/* Pengikisan tahunan: Mental dan Reputasi yang menumpuk di atas ambang menyusut tiap akhir tahun
 * (beban pikiran, kabar yang mulai terlupa). Susutnya sebanding dengan kelebihan di atas ambang,
 * jadi tidak pernah menjatuhkan nilai di bawah ambang. Nilai bisa ditimpa lewat -D untuk uji. */
#ifndef MENTAL_AMBANG
#define MENTAL_AMBANG 50       /* Mental di atas ini menyusut */
#endif
#ifndef MENTAL_PEMBAGI
#define MENTAL_PEMBAGI 3       /* susut = kelebihan / pembagi (makin kecil = makin kuat) */
#endif
#ifndef MENTAL_PEMBAGI_TUA
#define MENTAL_PEMBAGI_TUA 3   /* umur >= UMUR_BERAT: boleh dibuat lebih kecil (2) bila ingin Mental usia lanjut lebih tertekan */
#endif
#ifndef UMUR_BERAT
#define UMUR_BERAT 46
#endif
#ifndef REPUTASI_AMBANG
#define REPUTASI_AMBANG 30
#endif
#ifndef REPUTASI_PEMBAGI
#define REPUTASI_PEMBAGI 4
#endif
/* Tahun terakhir sebelum gerbang pamungkas (umur 96) bebas susut Mental: pertarungan Duskit sendiri menguras Mental,
 * dan ending mensyaratkan Mental minimum setelahnya. */
#define UMUR_BEBAS_SUSUT_MENTAL (UMUR_MIN_MENANG - 10)
static int susutTahunan(int nilai, int ambang, int pembagi) {
    return nilai > ambang ? (nilai - ambang + pembagi - 1) / pembagi : 0;
}

static const int UMUR_BOSS[3] = { 16, 46, 86 };   /* boss pamungkas (tingkat 3) muncul di umur 106 */

static int tentukanLompatan(const Player *p) { return p->umur < UMUR_DEWASA ? 5 : 10; }
static int biayaHidup(const Player *p) { return (p->umur <= UMUR_DEWASA ? 3 : (p->umur <= 66 ? 6 : 9)) + dendaBiayaHidup(p); }

static int rollCuaca(void) {
    int i, tot = 0, r;
    for (i = 0; i < JUMLAH_CUACA; i++) tot += CUACA_BOBOT[i];
    r = acak(1, tot);
    for (i = 0; i < JUMLAH_CUACA; i++) if ((r -= CUACA_BOBOT[i]) <= 0) return i;
    return CUACA_CERAH;
}

static void prolog(void) {
    gfx_scene_set(GFX_SC_PROLOG);
    bersihkanLayar();
    printf("=== SYNTAX ODYSSEY ===\n\n");
    printf("Aku membuka mata di tepi hutan yang diselimuti kabut pekat. Tanpa ingatan, tanpa nama, tanpa harta.\n");
    printf("Obor-obor desa terdekat berkedip lemah di kejauhan, dan di balik pepohonan sesuatu mengawasiku.\n\n");
    printf("[Tutorial]\n");
    printf("- Statistik: Kesehatan, Mental, Emas, Reputasi (0-100). Kesehatan atau Mental habis = gagal.\n");
    printf("- Tiap umur: 3 Hari Aksi, lalu 2 Hari Acak. Aksi yang kuulang menumbuhkan Jalur hidupku.\n");
    printf("- Tekan D (konsol: ?N) pada sebuah aksi untuk melihat cabang pohonnya.\n");
    printf("- \"Melihat pilihan aksi lainnya\" memakan 2 energi. Mental dan Reputasi yang menumpuk akan menyusut tiap akhir tahun.\n");
    printf("- Umur melompat +5 sampai 16, lalu +10. Ada boss di umur 16, 46, 86, dan penjaga terakhir di umur 106.\n");
    printf("- Emas 0 bukan akhir, tapi aku akan kelaparan: Kesehatan dan Mental turun tiap hari.\n\n");
    printf("1. Lanjut ke Umur 1\n");
    bacaAngka(1, 1);
    bersihkanLayar();
}

static void awalHari(Player *p, const char *jenis, int n, int total, int scene) {
    int dom;
    (void)scene;
    aksiHariBaru();
    p->cuaca = rollCuaca();
    resetEnergiHarian(p);
    segarkanFlag(p);
    gfx_scene_set(scene);
    bersihkanLayar();
    dom = jalurDominan(p->jalur);
    if (dom != JALUR_NONE)
        printf("######## UMUR %d | %s %d/%d | %s | %s ########\n", p->umur, jenis, n, total, NAMA_CUACA[p->cuaca], NAMA_JALUR[dom]);
    else
        printf("######## UMUR %d | %s %d/%d | %s ########\n", p->umur, jenis, n, total, NAMA_CUACA[p->cuaca]);
    catat("Umur %d, %s ke-%d. Cuaca %s.", p->umur, jenis, n, NAMA_CUACA[p->cuaca]);
    if (p->stat[STAT_KEKAYAAN] <= 0) {
        catatSambung(" Kantongku kosong dan perutku melilit.");
        ubahStat(p, STAT_KESEHATAN, -KELAPARAN_KES);
        ubahStat(p, STAT_MENTAL, -KELAPARAN_MEN);
        printf("[Kelaparan] Kantongku kosong. Kesehatan -%d, Mental -%d.\n", KELAPARAN_KES, KELAPARAN_MEN);
    }
}

/* Setelah tiap langkah: flag otomatis, dan warga menolong pemain berkarma baik yang sekarat. */
static void akhirLangkah(Player *p) {
    segarkanFlag(p);
    if (p->karma > KARMA_BAIK && p->stat[STAT_KESEHATAN] > 0 && p->stat[STAT_KESEHATAN] < 15 && peluang(35 + 5 * moodWarga(p))) {
        ubahStat(p, STAT_KESEHATAN, 12);
        printf("Warga yang mengenal kebaikanku menemukanku dan merawatku. Kesehatan +12.\n");
        catat("Warga yang mengenal kebaikanku menemukanku dan merawatku.");
    }
}

static Ending jalankanTahun(Player *p) {
    int hari, b;
    Ending e;

    for (hari = 1; hari <= HARI_AKSI; hari++) {
        awalHari(p, "Hari Aksi", hari, HARI_AKSI, GFX_SC_DAY);
        e = cekGagal(p);
        if (e != ENDING_NONE) return e;
        printf("Cuaca %s. Pagi ini aku akan...\n", NAMA_CUACA[p->cuaca]);
        while (p->energi > 0) {
            tampilStatus(p);
            if (jalankanAksiKerja(p)) break;
            akhirLangkah(p);
            e = cekGagal(p);
            if (e != ENDING_NONE) return e;
        }
        tungguEnter();
    }

    for (hari = 1; hari <= HARI_ACAK; hari++) {
        awalHari(p, "Hari Acak", hari, HARI_ACAK, GFX_SC_RANDOM);
        e = cekGagal(p);
        if (e != ENDING_NONE) return e;
        tampilStatus(p);
        if (p->karma <= KARMA_BURUK && peluang(40 * pctBuruk(p) / 100)) mulaiPemburuHadiah(p);
        else {
            jalankanHariAcak(p);
            if (cekGagal(p) == ENDING_NONE && p->umur >= 8 && peluang(25 * pctBuruk(p) / 100)) {
                printf("\nDi perjalanan, aku berpapasan dengan seseorang.\n");
                mulaiEncounter(p);
            }
        }
        akhirLangkah(p);
        e = cekGagal(p);
        if (e != ENDING_NONE) return e;
        tungguEnter();
    }

    for (b = 0; b < 3; b++) {
        if (p->umur != UMUR_BOSS[b]) continue;
        bersihkanLayar();
        mulaiBoss(p, b);
        e = cekGagal(p);
        if (e != ENDING_NONE) return e;
        if (b == 0) printf("\nBantuan berakhir. Selamat datang di permainan yang sebenarnya.\n");
        tungguEnter();
    }

    {
        int biaya = biayaHidup(p), pulih = PEMULIHAN_TAHUNAN + 2 * tierJalur(p, JALUR_AKAR) - dendaPulih(p);
        int mental = 3 * tierJalur(p, JALUR_LENTERA) - dendaMentalTahunan(p);
        int susutMen = p->umur >= UMUR_BEBAS_SUSUT_MENTAL ? 0
                     : susutTahunan(p->stat[STAT_MENTAL], MENTAL_AMBANG, p->umur >= UMUR_BERAT ? MENTAL_PEMBAGI_TUA : MENTAL_PEMBAGI);
        int susutRep = susutTahunan(p->stat[STAT_REPUTASI], REPUTASI_AMBANG, REPUTASI_PEMBAGI);
        ubahStat(p, STAT_KEKAYAAN, -biaya);
        ubahStat(p, STAT_KESEHATAN, pulih);
        if (mental) ubahStat(p, STAT_MENTAL, mental);
        printf("\nAkhir tahun: biaya hidup %d emas, Kesehatan +%d (pulih)", biaya, pulih);
        if (mental) printf(", Mental %+d", mental);
        printf(".\n");
        if (susutMen || susutRep) {
            ubahStat(p, STAT_MENTAL, -susutMen);
            ubahStat(p, STAT_REPUTASI, -susutRep);
            printf("Beban pikiran menumpuk dan kabar tentang diriku mulai terlupa: Mental -%d, Reputasi -%d.\n", susutMen, susutRep);
            catat("Beban pikiran menumpuk dan kabar tentang diriku mulai terlupa: Mental -%d, Reputasi -%d.", susutMen, susutRep);
        }
        catat("Akhir tahun, umur %d: Kesehatan %d, Mental %d, emas %d, Karma %d.", p->umur,
              p->stat[STAT_KESEHATAN], p->stat[STAT_MENTAL], p->stat[STAT_KEKAYAAN], p->karma);
    }
    tungguEnter();
    return cekGagal(p);
}

/* Pertarungan pamungkas sebelum ending. Kalah = ending gagal Kesehatan. */
static Ending bossTerakhir(Player *p) {
    Ending e;
    bersihkanLayar();
    printf("Umurku mencapai %d. Di ujung jalan, gerbang terakhir berderak terbuka...\n", p->umur);
    printf("Seorang ksatria berzirah hitam keunguan berdiri di sana, jubahnya menelan cahaya.\n");
    mulaiBoss(p, 3);
    e = cekGagal(p);
    if (e != ENDING_NONE) return e;
    printf("\nZirah hitam itu runtuh menjadi abu. Gerbang terakhir terbuka, dan kegelapan akhirnya pergi.\n");
    tungguEnter();
    return ENDING_NONE;
}

void jalankanGame(void) {
    Player p;
    Ending e = ENDING_NONE;

    inisialisasiPlayer(&p);
    aksiMulai();
    catatMulai();
    gfx_attach(&p);
    prolog();
    p.umur = 1;
    gfx_debug_setup(&p);   /* no-op kecuali build uji visual */

    while (e == ENDING_NONE) {
        e = jalankanTahun(&p);
        if (e == ENDING_NONE) p.umur += tentukanLompatan(&p);
        if (e == ENDING_NONE && p.umur >= UMUR_MIN_MENANG) e = bossTerakhir(&p);
        if (e == ENDING_NONE) e = cekMenang(&p);
    }
    catatEnding(&p, (int)e);
    gfx_ending((int)e);
    bersihkanLayar();
    tampilStatus(&p);
    tampilEnding(&p, e);
    catatSelesai();
}
