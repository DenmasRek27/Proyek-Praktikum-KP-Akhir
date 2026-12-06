#include <stdio.h>
#include "game.h"
#include "player.h"
#include "action.h"
#include "ending.h"
#include "combat.h"
#include "util.h"
#include "story.h"
#include "version.h"

#define BIAYA_HIDUP 3
#define PEMULIHAN_TAHUNAN 10

#define HARI_AKSI 3
#define HARI_ACAK 2

static const int UMUR_BOSS[3] = { 16, 46, 86 };   /* boss pamungkas (tingkat 3) muncul di umur 106 */

/* +5 sampai umur 16, setelah itu +10 */
static int tentukanLompatan(const Player *p) {
    return p->umur < UMUR_DEWASA ? 5 : 10;
}

static void prolog(void) {
    gfx_scene_set(GFX_SC_PROLOG);
    bersihkanLayar();
    printf("=== %s ===\n", GAME_TITLE_MAIN);
    printf("%s\n\n", GAME_SUBTITLE);
    printf("Kamu membuka mata di tepi hutan yang diselimuti kabut pekat. Tanpa ingatan, tanpa nama, tanpa harta.\n");
    printf("Obor-obor desa terdekat berkedip lemah di kejauhan, dan di balik pepohonan sesuatu mengawasimu.\n\n");
    printf("[Tutorial]\n");
    printf("- Statistik: Kesehatan, Mental, Kekayaan, Reputasi (0-100).\n");
    printf("- Tiap Umur: 3 Hari Aksi, lalu 2 Hari Acak.\n");
    printf("- Tiap Hari Aksi kamu punya Energi untuk beberapa aktivitas, atau ke Toko/Pandai Besi.\n");
#ifndef NO_DUSKIT
    printf("- Umur melompat: +5 sampai umur 16, lalu +10. Ada boss di umur 16, 46, dan 86, dan satu penjaga terakhir menunggu di ujung umur 106.\n");
#else
    printf("- Umur melompat: +5 sampai umur 16, lalu +10. Ada boss di umur 16, 46, dan 86.\n");
#endif
    printf("- Hasil tak pasti punya 5 tingkat (cenderung untung); Karma menggeser peluang.\n");
    printf("- Kesehatan, Mental, atau Kekayaan habis = gagal. Bertahan sampai umur 106 = tamat.\n\n");
    printf("1. Lanjut ke Umur 1\n");
    bacaAngka(1, 1);
    bersihkanLayar();
}

static Ending jalankanTahun(Player *p) {
    int hari, b;
    Ending e;

    for (hari = 1; hari <= HARI_AKSI; hari++) {
        resetEnergiHarian(p);
#ifndef NO_V53
        storyHariBaru(p, 1, hari);
#endif
        gfx_scene_set(GFX_SC_DAY);
        bersihkanLayar();
        printf("######## UMUR %d | Hari Aksi %d/%d ########", p->umur, hari, HARI_AKSI);
#ifndef NO_V53
        storyLaporHari(p);
#endif
        while (p->energi > 0) {
            tampilStatus(p);
            if (jalankanAksiKerja(p)) break;
            e = cekGagal(p);
            if (e != ENDING_NONE) return e;
        }
        tungguEnter();
    }

    for (hari = 1; hari <= HARI_ACAK; hari++) {
        resetEnergiHarian(p);
#ifndef NO_V53
        storyHariBaru(p, 0, hari);
#endif
        gfx_scene_set(GFX_SC_RANDOM);
        bersihkanLayar();
        printf("######## UMUR %d | Hari Acak %d/%d ########", p->umur, hari, HARI_ACAK);
#ifndef NO_V53
        storyLaporHari(p);
#endif
        tampilStatus(p);
        jalankanWaktuLuang(p);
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

#ifndef NO_V53
    {   /* pemulihan tahunan diperkuat jalur Akar, Kawan Desa, dan Lentera (tingkat 0 = tak ada efek) */
        int pulih = PEMULIHAN_TAHUNAN + storyPulihTahunan(p), mental = storyMentalTahunan(p);
        ubahStat(p, STAT_KEKAYAAN, -BIAYA_HIDUP);
        ubahStat(p, STAT_KESEHATAN, pulih);
        if (mental > 0) ubahStat(p, STAT_MENTAL, mental);
        printf("\nAkhir tahun: Kekayaan -%d (biaya hidup), Kesehatan +%d (pulih)", BIAYA_HIDUP, pulih);
        if (mental > 0) printf(", Mental +%d", mental);
        printf(".\n");
        storyCatat("Akhir tahun, umur %d: Kesehatan %d, Mental %d, emas %d.", p->umur, p->stat[STAT_KESEHATAN], p->stat[STAT_MENTAL], p->stat[STAT_KEKAYAAN]);
    }
#else
    ubahStat(p, STAT_KEKAYAAN, -BIAYA_HIDUP);
    ubahStat(p, STAT_KESEHATAN, PEMULIHAN_TAHUNAN);
    printf("\nAkhir tahun: Kekayaan -%d (biaya hidup), Kesehatan +%d (pulih).\n",
           BIAYA_HIDUP, PEMULIHAN_TAHUNAN);
#endif
    tungguEnter();
    return cekGagal(p);
}

#ifndef NO_DUSKIT
/* Pertarungan pamungkas sebelum ending. Kalah = ending gagal Kesehatan (cekGagal). */
static Ending bossTerakhir(Player *p) {
    Ending e;
    bersihkanLayar();
    printf("Umurmu mencapai %d. Di ujung jalan, gerbang terakhir berderak terbuka...\n", p->umur);
    printf("Seorang ksatria berzirah hitam keunguan berdiri di sana, jubahnya menelan cahaya.\n");
    mulaiBoss(p, 3);
    e = cekGagal(p);
    if (e != ENDING_NONE) return e;
    printf("\nZirah hitam itu runtuh menjadi abu. Gerbang terakhir terbuka, dan kegelapan akhirnya pergi.\n");
    tungguEnter();
    return ENDING_NONE;
}
#endif

void jalankanGame(void) {
    Player p;
    Ending e = ENDING_NONE;

    inisialisasiPlayer(&p);
    gfx_attach(&p);
#ifndef NO_V53
    storyMulai(&p);
#endif
    prolog();
    p.umur = 1;
    gfx_debug_setup(&p);   /* no-op kecuali build uji visual */

    while (e == ENDING_NONE) {
        e = jalankanTahun(&p);
        if (e == ENDING_NONE) p.umur += tentukanLompatan(&p);
#ifndef NO_DUSKIT
        if (e == ENDING_NONE && p.umur >= UMUR_MIN_MENANG) e = bossTerakhir(&p);   /* Duskit menjaga gerbang akhir */
#endif
        if (e == ENDING_NONE) e = cekMenang(&p); /* baru aktif di umur 106 */
    }
#ifndef NO_V53
    storyEnding(&p, (int)e);
#endif
    gfx_ending((int)e);
    bersihkanLayar();
    tampilStatus(&p);
    tampilEnding(e);
}
