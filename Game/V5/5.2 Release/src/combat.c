#include <stdio.h>
#include <string.h>
#include "combat.h"
#include "outcome.h"
#include "util.h"
#include "gfx/gfx.h"
#include "story.h"

typedef enum { TARGET_MUSUH, TARGET_PEDAGANG, TARGET_BOSS } JenisTarget;
typedef enum { KONDISI_NORMAL, KONDISI_TERLUKA, KONDISI_SAKIT, KONDISI_KESULITAN } Kondisi;

typedef struct {
    char nama[32];
    JenisTarget jenis;
    Kondisi kondisi;
    int hp;
    int kekuatan;
    int tingkat;   /* -1 bukan boss, 0..3 tingkat boss */
    int hpMaks;
    int giliran;   /* hitungan giliran musuh (pola serangan boss pamungkas) */
    int fase;
} Target;

static const char *NAMA_MUSUH[3] = { "Serigala Lapar", "Bandit Jalanan", "Beruang Hutan" };
#ifndef NO_DUSKIT   /* -DNO_DUSKIT mengembalikan perilaku V0.0.0.3 persis (untuk uji regresi) */
#define JUMLAH_BOSS 4
static const char *NAMA_BOSS[JUMLAH_BOSS] = { "Alfa Serigala", "Kepala Bandit", "Naga Perbatasan", "Duskit the Fallen Knight" };
static const int HP_BOSS[JUMLAH_BOSS] = { 70, 130, 200, 230 };
static const int KEKUATAN_BOSS[JUMLAH_BOSS] = { 6, 9, 13, 12 };
#else
#define JUMLAH_BOSS 3
static const char *NAMA_BOSS[JUMLAH_BOSS] = { "Alfa Serigala", "Kepala Bandit", "Naga Perbatasan" };
static const int HP_BOSS[JUMLAH_BOSS] = { 70, 130, 200 };
static const int KEKUATAN_BOSS[JUMLAH_BOSS] = { 6, 9, 13 };
#endif
static const char *LOKASI[4]     = { "hutan", "jalan desa", "tepi sungai", "gerbang kota" };

/* Buat target acak: 60% musuh, 40% pedagang. Kondisi disembunyikan sampai di-Assessment. */
static void buatTarget(Target *t) {
    int r;
    if (acak(1, 100) <= 60) {
        t->jenis = TARGET_MUSUH;
        strcpy(t->nama, NAMA_MUSUH[acak(0, 2)]);
        t->hp = acak(25, 40);
        t->kekuatan = acak(3, 6);
        r = acak(1, 3);
        if (r == 2) { t->kondisi = KONDISI_TERLUKA; t->hp /= 2; }
        else if (r == 3) t->kondisi = KONDISI_SAKIT;
        else t->kondisi = KONDISI_NORMAL;
    } else {
        t->jenis = TARGET_PEDAGANG;
        strcpy(t->nama, "Pedagang Keliling");
        t->hp = 20;
        t->kekuatan = 0;
        t->kondisi = (acak(1, 3) <= 2) ? KONDISI_KESULITAN : KONDISI_NORMAL;
    }
}

/* Assessment: tampilkan kondisi target (tidak mengubah apa pun, hanya info) */
static void assessment(const Target *t) {
    gfx_battle_status((int)t->kondisi);   /* hook: UI menampilkan info yang baru diungkap */
    gfx_event(GFX_EV_ASSESS, 0, 0);
    printf("[Assessment] %s ", t->nama);
    switch (t->kondisi) {
        case KONDISI_TERLUKA:    printf("memiliki luka terbuka, geraknya melambat.\n"); break;
        case KONDISI_SAKIT:      printf("terbatuk dan lemas, jelas sedang sakit.\n"); break;
        case KONDISI_KESULITAN:  printf("kesulitan menjual dagangannya dan butuh pembeli.\n"); break;
        default:                 printf("tampak sehat dan tidak terburu-buru.\n"); break;
    }
}

/* Return 1 bila encounter selesai */
static int serang(Player *p, Target *t, int assessed) {
    int dmg;
    if (t->jenis == TARGET_PEDAGANG) {
        gfx_event(GFX_EV_ROB, 0, 0);
        printf("Kamu merampok pedagang itu! Hartanya bertambah, namamu tercoreng.\n");
        ubahStat(p, STAT_KEKAYAAN, 8);
        ubahStat(p, STAT_REPUTASI, -10);
        ubahKarma(p, -10);
        return 1;
    }
#ifndef NO_V53
    dmg = acak(8, 14) + efekEq(p, EQ_PEDANG) + 3 * jalurTier(p, JALUR_PEDANG) + (p->buffDmg ? 6 : 0);   /* perk jalur Pedang */
#else
    dmg = acak(8, 14) + efekEq(p, EQ_PEDANG) + (p->buffDmg ? 6 : 0);
#endif
    if (assessed && (t->kondisi == KONDISI_TERLUKA || t->kondisi == KONDISI_SAKIT)) {
        dmg += 6; /* bonus dari hasil Assessment */
        printf("Kamu menyerang celah kelemahannya!\n");
    }
    t->hp -= dmg;
    gfx_event(GFX_EV_PLAYER_ATTACK, dmg, t->hp < 0 ? 0 : t->hp);   /* animasi dulu, lalu teks */
    printf("Seranganmu menimbulkan %d damage.\n", dmg);
    if (t->hp <= 0) {
        gfx_event(GFX_EV_ENEMY_DEATH, 0, 0);
        printf("%s tumbang. Kamu menjarah sedikit bekal.\n", t->nama);
        ubahStat(p, STAT_KEKAYAAN, 5);
        ubahStat(p, STAT_REPUTASI, 3);
        return 1;
    }
    return 0;
}

static int negosiasi(Player *p, Target *t, int assessed) {
    /* Assessment pada pedagang yang kesulitan memberi bonus peluang */
    int bonus = (assessed && t->kondisi == KONDISI_KESULITAN) ? 20 : 0;
#ifndef NO_V53
    if (t->jenis == TARGET_PEDAGANG) bonus += 3 * jalurTier(p, JALUR_KANTONG);   /* perk jalur Kantong */
    bonus += storyBonusUmum(p);
#endif
    Outcome o = tentukanOutcome(karmaEfektif(p), bonus);
    int untung;
    gfx_event(GFX_EV_TALK, 0, 0);
    if (t->jenis == TARGET_BOSS) { printf("%s tidak mau diajak bicara.\n", t->nama); return 0; }
    printf("Hasil negosiasi: %s\n", namaOutcome(o));
    if (t->jenis == TARGET_PEDAGANG) {
        untung = deltaOutcome(o) + (bonus ? 5 : 0);
        ubahStat(p, STAT_KEKAYAAN, untung);
        if (untung > 0) ubahKarma(p, 1);
        printf("Transaksi selesai (kekayaan %+d).\n", untung);
        return 1;
    }
    if (o <= OUT_UNTUNG) {
        printf("%s mengurungkan niatnya dan pergi.\n", t->nama);
        ubahStat(p, STAT_REPUTASI, 2);
        ubahKarma(p, 2);
        return 1;
    }
    printf("%s tidak menggubris bicaramu.\n", t->nama);
    return 0;
}

static int kabur(Player *p, Target *t) {
    if (t->jenis == TARGET_PEDAGANG) {
        gfx_event(GFX_EV_FLEE, 0, 0);
        printf("Kamu pergi begitu saja.\n");
        return 1;
    }
    if (t->jenis == TARGET_BOSS) {
        printf("Tidak ada jalan kabur dari %s!\n", t->nama);
        return 0;
    }
#ifndef NO_V53
    if (tentukanOutcome(karmaEfektif(p), storyBonusUmum(p) + 15 * jalurTier(p, JALUR_LANGKAH) + (punyaFlag(p, FLG_KAWAN_HUTAN) ? KAWAN_HUTAN_KABUR : 0)) <= OUT_NETRAL) {
#else
    if (tentukanOutcome(karmaEfektif(p), 0) <= OUT_NETRAL) {
#endif
        gfx_event(GFX_EV_FLEE, 0, 0);
        printf("Kamu berhasil kabur.\n");
        return 1;
    }
    printf("Kamu gagal kabur!\n");
    return 0;
}

#ifndef NO_DUSKIT
/* Boss pamungkas: pola 3 serangan biasa + 1 "Lubang Hitam" (2x kekuatan, juga menguras Mental).
 * Di bawah 50% HP: fase 2, kekuatan +2 dan Lubang Hitam datang tiap giliran ke-3. */
static void giliranDuskit(Player *p, Target *t) {
    int dmg, interval;
    if (!t->fase && t->hp * 2 <= t->hpMaks) {
        t->fase = 1; t->kekuatan += 2;
        gfx_event(GFX_EV_PHASE, 0, 0);
        printf("Segel pada zirah %s retak! Kegelapan di dalamnya meluap.\n", t->nama);
    }
    t->giliran++;
    interval = t->fase ? 3 : 4;
    dmg = t->kekuatan + acak(0, 3) - efekEq(p, EQ_ZIRAH);
    if (t->giliran % interval == 0) {
        dmg = t->kekuatan * 2 + acak(0, 4) - efekEq(p, EQ_ZIRAH);
        if (dmg < 1) dmg = 1;
        ubahStat(p, STAT_KESEHATAN, -dmg);
        ubahStat(p, STAT_MENTAL, -6);
        gfx_event(GFX_EV_BLACKHOLE, dmg, 0);
        printf("%s membuka LUBANG HITAM! Kesehatan -%d, Mental -6.\n", t->nama, dmg);
    } else {
        if (dmg < 1) dmg = 1;
        ubahStat(p, STAT_KESEHATAN, -dmg);
        gfx_event(GFX_EV_ENEMY_ATTACK, dmg, 0);
        printf("%s menyerangmu: Kesehatan -%d.\n", t->nama, dmg);
    }
    if (p->stat[STAT_KESEHATAN] <= 0) gfx_event(GFX_EV_PLAYER_DEATH, 0, 0);
}
#endif

static void giliranMusuh(Player *p, Target *t) {
    int dmg;
#ifndef NO_DUSKIT
    if (t->tingkat == 3) { giliranDuskit(p, t); return; }
#endif
    dmg = t->kekuatan + acak(0, 3) - efekEq(p, EQ_ZIRAH);
    if (dmg < 1) dmg = 1;
    ubahStat(p, STAT_KESEHATAN, -dmg);
    gfx_event(GFX_EV_ENEMY_ATTACK, dmg, 0);
    printf("%s menyerangmu: Kesehatan -%d.\n", t->nama, dmg);
    if (p->stat[STAT_KESEHATAN] <= 0) gfx_event(GFX_EV_PLAYER_DEATH, 0, 0);
}

static void jalankanEncounter(Player *p, Target *t) {
    int assessed = 0, selesai = 0, pilih;

    while (!selesai && p->stat[STAT_KESEHATAN] > 0) {
        printf("\n[Kesehatan %d | Ramuan %d/%d/%d]\n", p->stat[STAT_KESEHATAN],
               p->ramuan[RAMUAN_HEAL], p->ramuan[RAMUAN_DMG], p->ramuan[RAMUAN_KARMA]);
        printf("1. Serang\n2. Aksi (Negosiasi/Bicara)\n3. Item (Ramuan)\n4. Assessment\n5. Kabur\n");
        pilih = bacaAngka(1, 5);

        if (pilih == 3 && !pakaiRamuan(p, 1)) continue; /* batal tidak memakan giliran */
        if (pilih == 4 && assessed) {
            printf("Kamu sudah memeriksa target ini.\n");
            continue;
        }

        switch (pilih) {
            case 1: selesai = serang(p, t, assessed); break;
            case 2: selesai = negosiasi(p, t, assessed); break;
            case 4: assessed = 1; assessment(t); break;
            case 5: selesai = kabur(p, t); break;
        }
        if (!selesai && t->jenis != TARGET_PEDAGANG) giliranMusuh(p, t);
    }
    p->buffDmg = 0;
}

void mulaiEncounter(Player *p) {
    Target t;
    buatTarget(&t);
    t.tingkat = -1; t.hpMaks = t.hp; t.giliran = 0; t.fase = 0;
    gfx_battle_begin(t.nama, (int)t.jenis, -1, t.hp);
    printf("\nKamu bertemu %s di %s, apa yang kamu mau lakukan?\n",
           t.nama, LOKASI[acak(0, 3)]);
    jalankanEncounter(p, &t);
    gfx_battle_end();
}

void mulaiBoss(Player *p, int tingkat) {
    Target t;
    strcpy(t.nama, NAMA_BOSS[tingkat]);
    t.jenis = TARGET_BOSS;
    t.kondisi = KONDISI_NORMAL;
    t.hp = HP_BOSS[tingkat];
    t.kekuatan = KEKUATAN_BOSS[tingkat];
    t.tingkat = tingkat; t.hpMaks = t.hp; t.giliran = 0; t.fase = 0;
    gfx_battle_begin(t.nama, (int)t.jenis, tingkat, t.hp);
    gfx_event(GFX_EV_BOSS_INTRO, tingkat, 0);
    printf("\n!!! %s menghadangmu !!! Tidak ada jalan kabur.\n", t.nama);
    jalankanEncounter(p, &t);
    if (p->stat[STAT_KESEHATAN] > 0) {
        printf("Kamu mengalahkan %s!\n", t.nama);
        ubahStat(p, STAT_REPUTASI, 10);
        ubahStat(p, STAT_KEKAYAAN, 10);
#ifndef NO_V53
        storyBossKalah(p, tingkat);
#endif
    }
    gfx_battle_end();
}
