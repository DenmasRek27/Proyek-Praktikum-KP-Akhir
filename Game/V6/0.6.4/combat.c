#include <stdio.h>
#include <string.h>
#include "combat.h"
#include "aksi.h"
#include "outcome.h"
#include "shop.h"
#include "util.h"
#include "chronicle.h"

typedef enum { TARGET_MUSUH, TARGET_PEDAGANG, TARGET_BOSS } JenisTarget;
typedef enum { KONDISI_NORMAL, KONDISI_TERLUKA, KONDISI_SAKIT, KONDISI_KESULITAN } Kondisi;
enum { JR_BIASA, JR_TEBAS, JR_PERISAI, JR_TARUHAN, JR_PEMBURU, JR_RACUN, JR_SIHIR, JUMLAH_JURUS };

typedef struct {
    char nama[32];
    JenisTarget jenis;
    Kondisi kondisi;
    int hp, hpMaks, kekuatan;
    int tingkat;        /* -1 bukan boss, 0..3 */
    int giliran, fase;
    int racun, bleed;   /* sisa giliran efek pada musuh */
    int howl;           /* serangan berikutnya 1.5x */
    int jarah;          /* pedagang yang diserang: hadiah khusus, bukan bekal biasa */
    int kawal;
} Target;

/* Status sesi pertarungan di sisi pemain */
static struct { int cd[JUMLAH_JURUS], assessed, guard, burn, blind, matiKirim; } S;

static const char *NAMA_JURUS[JUMLAH_JURUS] = { "Serangan Biasa", "Tebasan Penembus", "Perisai Baja", "Taruhan Takdir",
    "Tebasan Pemburu", "Tusukan Beracun", "Sihir Penyerap" };
static const char *DESK_JURUS[JUMLAH_JURUS] = { "standar", "1.4x, berdarah", "tahan 75%, pantulkan", "dadu karma",
    "keras, kritis jika diamati", "meracuni 3 giliran", "serap nyawa, Mental -4" };
static const int CD_JURUS[JUMLAH_JURUS] = { 0, 2, 2, 3, 2, 3, 2 };

static const char *NAMA_MUSUH[3] = { "Serigala Lapar", "Bandit Jalanan", "Beruang Hutan" };
static const char *NAMA_BOSS[4] = { "Alfa Serigala", "Kepala Bandit", "Naga Perbatasan", "Duskit the Fallen Knight" };
static const int HP_BOSS[4] = { 70, 130, 200, 230 };
static const int KEKUATAN_BOSS[4] = { 6, 9, 13, 12 };

static const char *lokasiTeks(int bg) {
    switch (bg) {
    case BG_HUTAN: return "hutan";
    case BG_RERUNTUHAN: return "reruntuhan tua";
    case BG_SUNGAI: return "tepi sungai";
    case BG_PERBATASAN: return "jalan perbatasan";
    case BG_PASAR: return "pasar";
    case BG_DESA: return "jalan desa";
    case BG_PADANG: return "padang rumput";
    case BG_PUNCAK: return "jalur pegunungan";
    case BG_BAHAYA: return "jalan yang berbahaya";
    default: return "gerbang kota";
    }
}

/* ---------- Target ---------- */
static void buatTarget(Target *t, const Player *p, int bg) {
    int r, hutan, ramai, pedagang;
    memset(t, 0, sizeof *t);
    t->tingkat = -1;
    hutan = (bg == BG_HUTAN || bg == BG_RERUNTUHAN || bg == BG_SUNGAI || bg == BG_PADANG);
    ramai = (bg == BG_PASAR || bg == BG_DESA || bg == BG_PERBATASAN);
    (void)hutan; (void)ramai;
    pedagang = 20;                       /* 80% musuh, 20% pedagang ("beruntung sekali") */
    if (!peluang(pedagang)) {
        int k = hutan ? (acak(0, 1) ? 0 : 2) : (bg == BG_PERBATASAN || bg == BG_BAHAYA || bg == BG_PUNCAK) ? (acak(0, 1) ? 1 : 0) : 1;
        strcpy(t->nama, NAMA_MUSUH[k]);
        t->jenis = TARGET_MUSUH;
        t->hp = acak(25, 40) + (k == 2 ? 10 : 0);
        t->kekuatan = acak(3, 6) + (k == 2 ? 1 : 0);
        r = acak(1, 3);
        t->kondisi = r == 2 ? KONDISI_TERLUKA : r == 3 ? KONDISI_SAKIT : KONDISI_NORMAL;
        if (r == 2) t->hp /= 2;
        t->hp += p->umur * 2 / 5;           /* musuh makin kuat seiring umur */
        t->kekuatan += p->umur / 20;
    } else {
        strcpy(t->nama, "Pedagang Keliling");
        t->jenis = TARGET_PEDAGANG;
        t->hp = 20;
        t->kondisi = acak(1, 3) <= 2 ? KONDISI_KESULITAN : KONDISI_NORMAL;
    }
    t->hpMaks = t->hp;
}

/* ---------- Status ke UI ---------- */
static void sinkron(const Target *t) {
    int m = 0;
    if (S.burn > 0) m |= GFX_ST_P_BURN;
    if (S.blind > 0) m |= GFX_ST_P_BLIND;
    if (S.guard) m |= GFX_ST_P_GUARD;
    if (t->racun > 0) m |= GFX_ST_E_POISON;
    if (t->bleed > 0) m |= GFX_ST_E_BLEED;
    if (t->howl) m |= GFX_ST_E_HOWL;
    gfx_combat_state(m, t->hp < 0 ? 0 : t->hp);
}

static void cekMatiPemain(const Player *p) {
    if (p->stat[STAT_KESEHATAN] <= 0 && !S.matiKirim) { S.matiKirim = 1; gfx_event(GFX_EV_PLAYER_DEATH, 0, 0); }
}

static void assessment(const Target *t) {
    gfx_battle_status((int)t->kondisi);
    gfx_event(GFX_EV_ASSESS, 0, 0);
    printf("[Assessment] %s ", t->nama);
    switch (t->kondisi) {
    case KONDISI_TERLUKA:   printf("memiliki luka terbuka, geraknya melambat.\n"); break;
    case KONDISI_SAKIT:     printf("terbatuk dan lemas, jelas sedang sakit.\n"); break;
    case KONDISI_KESULITAN: printf("kesulitan menjual dagangannya dan butuh pembeli.\n"); break;
    default:                printf("tampak sehat dan tidak terburu-buru.\n"); break;
    }
}

/* ---------- Sisi pemain ---------- */
static int menang(Player *p, Target *t) {
    gfx_event(GFX_EV_ENEMY_DEATH, 0, 0);
    if (t->jarah) { printf("%s tumbang.\n", t->nama); return 1; }
    printf("%s tumbang. Aku menjarah sedikit bekal.\n", t->nama);
    ubahStat(p, STAT_KEKAYAAN, 5);
    ubahStat(p, STAT_REPUTASI, 3);
    return 1;
}

/* Kurangi HP musuh + animasi. Return 1 bila musuh tumbang. */
static int lukai(Player *p, Target *t, int dmg, int khusus) {
    (void)khusus;
    if (S.blind > 0) { dmg = (dmg + 1) / 2; S.blind = 0; printf("Pasir di mataku melemahkan seranganku.\n"); }
    t->hp -= dmg;
    gfx_event(khusus ? GFX_EV_SPECIAL_ATK : GFX_EV_PLAYER_ATTACK, dmg, t->hp < 0 ? 0 : t->hp);
    printf("Seranganku menimbulkan %d damage.\n", dmg);
    return t->hp <= 0 ? menang(p, t) : 0;
}

static void pantulDuskit(Player *p, const Target *t) {      /* pasif Zirah Terkutuk */
    if (t->tingkat != 3) return;
    ubahStat(p, STAT_KESEHATAN, -2);
    printf("Zirah Terkutuk memantulkan 2 damage padaku.\n");
    cekMatiPemain(p);
}

static int dasarSerang(const Player *p) {
    int d = acak(8, 14) + efekEq(p, EQ_PEDANG) + 3 * tierJalur(p, JALUR_PEDANG) + (p->buffDmg ? 6 : 0) - dendaDmg(p);
    return d < 1 ? 1 : d;
}

static int jurusAda(const Player *p, int j) {
    switch (j) {
    case JR_BIASA:   return 1;
    case JR_TEBAS:   return p->levelEq[EQ_PEDANG] >= 0;
    case JR_PERISAI: return p->levelEq[EQ_ZIRAH] >= 0;
    case JR_TARUHAN: return p->levelEq[EQ_AMULET] >= 0;
    case JR_PEMBURU: return punyaFlag(p, FLG_PEDANG1);
    case JR_RACUN:   return punyaFlag(p, FLG_AKAR1);
    case JR_SIHIR:   return punyaFlag(p, FLG_LENTERA1);
    }
    return 0;
}

/* Return: -1 batal (tanpa memakai giliran), 0 giliran terpakai, 1 musuh tumbang */
static int jurus(Player *p, Target *t, int j) {
    int dmg, done = 0, bonus;
    Outcome o;
    if (S.cd[j] > 0) { printf("%s masih dalam jeda (%d giliran).\n", NAMA_JURUS[j], S.cd[j]); return -1; }
    switch (j) {
    case JR_BIASA:
        dmg = dasarSerang(p);
        if (S.assessed && (t->kondisi == KONDISI_TERLUKA || t->kondisi == KONDISI_SAKIT)) {
            dmg += 6; printf("Aku menyerang celah kelemahannya!\n");
        }
        done = lukai(p, t, dmg, 0);
        if (!done) pantulDuskit(p, t);
        break;
    case JR_TEBAS:
        dmg = dasarSerang(p) * 14 / 10;
        printf("Aku menebas menembus pertahanannya!\n");
        done = lukai(p, t, dmg, 1);
        if (!done) { t->bleed = 2; printf("%s berdarah.\n", t->nama); pantulDuskit(p, t); }
        break;
    case JR_PERISAI:
        S.guard = 1;
        printf("Aku merapatkan zirah dan bersiap menahan serangan berikutnya.\n");
        break;
    case JR_TARUHAN:
        bonus = bonusUmum(p);
        o = tentukanOutcome(karmaTotal(p), bonus);
        printf("Aku menyerahkan nasib pada takdir: %s.\n", namaOutcome(o));
        if (outcomeBagus(o)) {
            ubahStat(p, STAT_KESEHATAN, 18); p->buffDmg = 1;
            printf("Tubuhku hangat. Kesehatan +18, seranganku menguat.\n");
            gfx_event(GFX_EV_POTION, RAMUAN_HEAL, 0);
        } else if (o >= OUT_RUGI) {
            ubahStat(p, STAT_MENTAL, -5); printf("Takdir menolak. Mental -5.\n");
        } else printf("Takdir diam saja.\n");
        break;
    case JR_PEMBURU:
        dmg = acak(14, 20) + efekEq(p, EQ_PEDANG);
        if (S.assessed) { dmg += 10; printf("Aku menusuk titik lemah yang sudah kuamati: kritis!\n"); }
        done = lukai(p, t, dmg, 1);
        if (!done) pantulDuskit(p, t);
        break;
    case JR_RACUN:
        dmg = acak(6, 9);
        done = lukai(p, t, dmg, 1);
        if (!done) { t->racun = 3; printf("%s teracuni.\n", t->nama); }
        break;
    case JR_SIHIR:
        ubahStat(p, STAT_MENTAL, -4);
        dmg = acak(11, 16);
        done = lukai(p, t, dmg, 1);
        ubahStat(p, STAT_KESEHATAN, dmg / 2);
        printf("Nyawa musuh mengalir padaku: Kesehatan +%d, Mental -4.\n", dmg / 2);
        break;
    }
    S.cd[j] = CD_JURUS[j] > 0 ? CD_JURUS[j] + 1 : 0;   /* dikurangi di akhir giliran ini juga */
    return done ? 1 : 0;
}

static int menuSerang(Player *p, Target *t) {
    int ids[JUMLAH_JURUS], n = 0, j, c, r;
    for (j = 0; j < JUMLAH_JURUS; j++) if (jurusAda(p, j)) ids[n++] = j;
    if (n == 1) return jurus(p, t, JR_BIASA);
    for (;;) {
        for (c = 0; c < n; c++) {
            j = ids[c];
            if (S.cd[j] > 0) printf("%d. %s - jeda %d giliran\n", c + 1, NAMA_JURUS[j], S.cd[j] - 1 > 0 ? S.cd[j] - 1 : 1);
            else printf("%d. %s - %s\n", c + 1, NAMA_JURUS[j], DESK_JURUS[j]);
        }
        printf("%d. Batal\n", n + 1);
        c = bacaAngka(1, n + 1);
        if (c == n + 1) return -1;
        r = jurus(p, t, ids[c - 1]);
        if (r != -1) return r;
    }
}

static int negosiasi(Player *p, Target *t) {
    int bonus = (S.assessed && t->kondisi == KONDISI_KESULITAN) ? 20 : 0;
    Outcome o = tentukanOutcome(karmaTotal(p), bonus + bonusUmum(p));
    gfx_event(GFX_EV_TALK, 0, 0);
    if (t->jenis == TARGET_BOSS) { printf("%s tidak mau diajak bicara.\n", t->nama); return 0; }
    printf("Hasil negosiasi: %s.\n", namaOutcome(o));
    if (outcomeBagus(o)) {
        printf("%s mengurungkan niatnya dan pergi.\n", t->nama);
        ubahStat(p, STAT_REPUTASI, 2); ubahKarma(p, 2);
        return 1;
    }
    printf("%s tidak menggubris bicaraku.\n", t->nama);
    return 0;
}

static int kabur(Player *p, Target *t) {
    if (t->jenis == TARGET_BOSS) { printf("Tidak ada jalan kabur dari %s!\n", t->nama); return 0; }
    if (tentukanOutcome(karmaTotal(p), bonusUmum(p) + 15 * tierJalur(p, JALUR_LANGKAH)) <= OUT_NETRAL) {
        gfx_event(GFX_EV_FLEE, 0, 0);
        printf("Aku berhasil kabur.\n");
        return 1;
    }
    printf("Aku gagal kabur!\n");
    return 0;
}

/* ---------- Sisi musuh ---------- */
static int terima(Player *p, Target *t, int dasar) {            /* zirah + Perisai Baja */
    int d = dasar - efekEq(p, EQ_ZIRAH), pantul;
    if (d < 1) d = 1;
    if (S.guard) {
        d = d * 25 / 100; if (d < 1) d = 1;
        pantul = 5 + 2 * (p->levelEq[EQ_ZIRAH] > 0 ? p->levelEq[EQ_ZIRAH] : 0);
        t->hp -= pantul;
        printf("Perisai bajaku menahan sebagian besar serangan dan memantulkan %d damage.\n", pantul);
    }
    return d;
}

static int intervalBoss(const Target *t) {
    switch (t->tingkat) {
    case 2: return t->fase ? 2 : 3;
    case 3: return t->fase ? 3 : 4;
    default: return 3;
    }
}

/* Return 1 bila musuh tumbang (karena pantulan perisai) */
static int giliranMusuh(Player *p, Target *t) {
    int dmg, serang = 1, bs;
    if (t->tingkat >= 2 && !t->fase && t->hp * 2 <= t->hpMaks) {
        t->fase = 1;
        gfx_event(GFX_EV_PHASE, 0, 0);
        if (t->tingkat == 3) { t->kekuatan += 2; printf("Segel pada zirah %s retak! Kegelapan di dalamnya meluap.\n", t->nama); }
        else printf("Sisik %s memerah. Napas apinya datang makin sering!\n", t->nama);
    }
    t->giliran++;
    if (t->jenis == TARGET_BOSS && t->giliran % intervalBoss(t) == 0) {
        switch (t->tingkat) {
        case 0:     /* Alfa Serigala: tanpa damage, menguatkan serangan berikut */
            t->howl = 1; ubahStat(p, STAT_MENTAL, -4);
            gfx_event(GFX_EV_BOSS_SKILL, 0, 0);
            printf("%s melolong memanggil kawanannya! Mental -4, serangan berikutnya menguat.\n", t->nama);
            serang = 0; break;
        case 1:     /* Kepala Bandit */
            dmg = terima(p, t, t->kekuatan + acak(0, 3));
            ubahStat(p, STAT_KESEHATAN, -dmg);
            bs = acak(3, 6); if (bs > p->stat[STAT_KEKAYAAN]) bs = p->stat[STAT_KEKAYAAN];
            ubahStat(p, STAT_KEKAYAAN, -bs); S.blind = 1;
            gfx_event(GFX_EV_BOSS_SKILL, dmg, 1);
            printf("%s melempar pasir dan merampas kantongku! Kesehatan -%d, emas -%d, seranganku berikutnya melemah.\n", t->nama, dmg, bs);
            break;
        case 2:     /* Naga Perbatasan */
            dmg = terima(p, t, t->kekuatan * 15 / 10 + acak(0, 3));
            ubahStat(p, STAT_KESEHATAN, -dmg); S.burn = 2;
            gfx_event(GFX_EV_BOSS_SKILL, dmg, 2);
            printf("%s menyemburkan NAPAS API! Kesehatan -%d, aku terbakar.\n", t->nama, dmg);
            break;
        default:    /* Duskit */
            dmg = terima(p, t, t->kekuatan * 2 + acak(0, 4));
            ubahStat(p, STAT_KESEHATAN, -dmg); ubahStat(p, STAT_MENTAL, -6);
            gfx_event(GFX_EV_BLACKHOLE, dmg, 0);
            printf("%s membuka LUBANG HITAM! Kesehatan -%d, Mental -6.\n", t->nama, dmg);
            break;
        }
    } else {
        dmg = t->kekuatan + acak(0, 3);
        if (t->howl) { dmg = dmg * 3 / 2; t->howl = 0; }
        dmg = terima(p, t, dmg);
        ubahStat(p, STAT_KESEHATAN, -dmg);
        gfx_event(GFX_EV_ENEMY_ATTACK, dmg, 0);
        printf("%s menyerangku: Kesehatan -%d.\n", t->nama, dmg);
    }
    if (serang) S.guard = 0;
    cekMatiPemain(p);
    if (t->hp <= 0) return menang(p, t);
    return 0;
}

static int tickMusuh(Player *p, Target *t) {
    int d = 0;
    if (t->racun > 0) { d += 6; t->racun--; }
    if (t->bleed > 0) { d += 4; t->bleed--; }
    if (!d) return 0;
    t->hp -= d;
    printf("Racun dan luka menggerogoti %s: -%d HP.\n", t->nama, d);
    sinkron(t);
    return t->hp <= 0 ? menang(p, t) : 0;
}

static void tickPemain(Player *p) {
    if (S.burn > 0) {
        S.burn--;
        ubahStat(p, STAT_KESEHATAN, -4);
        printf("Api masih membakar kulitku: Kesehatan -4.\n");
        cekMatiPemain(p);
    }
}

/* Return 1 bila musuh dikalahkan */
static int jalankanEncounter(Player *p, Target *t) {
    int selesai = 0, pilih, r, j;
    memset(&S, 0, sizeof S);
    while (!selesai && p->stat[STAT_KESEHATAN] > 0) {
        sinkron(t);
        printf("\n[Kesehatan %d | Ramuan %d/%d/%d/%d/%d]\n", p->stat[STAT_KESEHATAN],
               p->ramuan[0], p->ramuan[1], p->ramuan[2], p->ramuan[3], p->ramuan[4]);
        printf("1. Serang\n2. Aksi (Negosiasi/Bicara)\n3. Item (Ramuan)\n4. Assessment\n5. Kabur\n");
        pilih = bacaAngka(1, 5);
        if (pilih == 3 && !pakaiRamuan(p, 1)) continue;
        if (pilih == 4 && S.assessed) { printf("Aku sudah memeriksa target ini.\n"); continue; }
        switch (pilih) {
        case 1: r = menuSerang(p, t); if (r < 0) continue; selesai = r; break;
        case 2: selesai = negosiasi(p, t); break;
        case 4: S.assessed = 1; assessment(t); break;
        case 5: selesai = kabur(p, t); break;
        }
        if (!selesai && p->stat[STAT_KESEHATAN] > 0) {
            if (tickMusuh(p, t)) selesai = 1;
            else if (giliranMusuh(p, t)) selesai = 1;
            if (!selesai) tickPemain(p);
            for (j = 0; j < JUMLAH_JURUS; j++) if (S.cd[j] > 0) S.cd[j]--;
        }
    }
    p->buffDmg = 0;
    sinkron(t);
    return t->hp <= 0 && p->stat[STAT_KESEHATAN] > 0;
}

/* ---------- Pedagang keliling ---------- */
static void hadiahJarahan(Player *p, const Target *t) {
    int n = acak(15, 25) + (t->kawal ? 8 : 0), i;
    ubahStat(p, STAT_KEKAYAAN, n);
    ubahKarma(p, -15); ubahStat(p, STAT_REPUTASI, -15);
    printf("Aku merampas %d emas dari barang dagangannya. Namaku tercoreng (Karma -15, Reputasi -15).\n", n);
    catatSambung(" Aku merampasnya. Namaku tercoreng.");
    if (acak(0, 1)) { i = acak(0, JUMLAH_EQ - 1); p->bahan[i]++; printf("Aku juga mengambil 1 %s.\n", NAMA_BAHAN[i]); }
    else {
        i = acak(0, JUMLAH_RAMUAN - 1);
        if (tambahRamuan(p, i, 1)) printf("Aku juga mengambil 1 %s.\n", NAMA_RAMUAN[i]);
        else printf("Tas ramuanku penuh, aku meninggalkan %s.\n", NAMA_RAMUAN[i]);
    }
}

static void interaksiPedagang(Player *p, Target *t) {
    int pilih;
    for (;;) {
        printf("\n1. Buka toko keliling\n2. Bunuh dan jarah\n3. Tinggalkan\n");
        pilih = bacaAngka(1, 3);
        if (pilih == 3) { gfx_event(GFX_EV_FLEE, 0, 0); printf("Aku melanjutkan perjalanan.\n"); return; }
        if (pilih == 1) {
            if (p->karma <= KARMA_TOLAK_DAGANG) { printf("Pedagang itu mengenali namaku dan menolak berdagang denganku.\n"); continue; }
            g_diskonKeliling = DISKON_PEDAGANG_PCT;
            printf("Ia membuka dagangannya dengan diskon %d%% dari harga toko.\n", g_diskonKeliling);
            gfx_push(GFX_SC_SHOP); bukaToko(p); gfx_pop();
            g_diskonKeliling = 0;
            continue;
        }
        t->kawal = p->karma <= -15;
        t->jenis = TARGET_MUSUH; t->jarah = 1;
        t->hp = t->hpMaks = t->kawal ? 55 : 35;
        t->kekuatan = t->kawal ? 8 : 5;
        t->kondisi = KONDISI_NORMAL;
        if (t->kawal) printf("Seorang pengawal bayaran melompat keluar dari balik gerobak!\n");
        else printf("Pedagang itu mencabut belati. Ia tidak akan menyerah begitu saja!\n");
        gfx_battle_begin(t->nama, GFX_TARGET_MUSUH, -1, t->hp);
        if (jalankanEncounter(p, t)) hadiahJarahan(p, t);
        return;
    }
}

/* ---------- API ---------- */
void mulaiEncounterDi(Player *p, int bg) {
    Target t;
    buatTarget(&t, p, bg);
    gfx_battle_begin(t.nama, (int)t.jenis, -1, t.hp);
    if (t.jenis == TARGET_PEDAGANG) {
        printf("\nBeruntung sekali: aku berpapasan dengan %s di %s. Ia menurunkan barang dagangannya.\n", t.nama, lokasiTeks(bg));
        catat("Beruntung sekali: aku berpapasan dengan seorang pedagang keliling di %s.", lokasiTeks(bg));
        memset(&S, 0, sizeof S);
        interaksiPedagang(p, &t);
    } else {
        printf("\nAku berhadapan dengan %s di %s, apa yang ingin kulakukan?\n", t.nama, lokasiTeks(bg));
        catat("Aku berhadapan dengan %s di %s.", t.nama, lokasiTeks(bg));
        if (jalankanEncounter(p, &t)) catatSambung(" Aku menang.");
        else if (p->stat[STAT_KESEHATAN] > 0) catatSambung(" Aku keluar dari pertarungan itu dengan selamat.");
        else catatSambung(" Aku tumbang.");
    }
    gfx_battle_end();
}

void mulaiEncounter(Player *p) {
    static const int LOK[3] = { BG_HUTAN, BG_PERBATASAN, BG_SUNGAI };
    mulaiEncounterDi(p, LOK[acak(0, 2)]);
}

void mulaiPemburuHadiah(Player *p) {
    Target t;
    memset(&t, 0, sizeof t);
    strcpy(t.nama, "Pemburu Hadiah");
    t.jenis = TARGET_MUSUH; t.tingkat = -1;
    t.hp = t.hpMaks = 45 + p->umur * 2 / 5;
    t.kekuatan = 7 + p->umur / 20;
    gfx_battle_begin(t.nama, GFX_TARGET_MUSUH, -1, t.hp);
    printf("\nSeorang pemburu hadiah menghadang jalanku. \"Kepalamu ada harganya,\" katanya.\n");
    catat("Seorang pemburu hadiah menghadang jalanku. Kepalaku ada harganya.");
    if (jalankanEncounter(p, &t)) {
        ubahStat(p, STAT_KEKAYAAN, 8);
        printf("Kantong hadiahnya jadi milikku (emas +8).\n");
    }
    gfx_battle_end();
}

/* Penghuni tambang. tingkat 1 = musuh sedang, 2 = musuh tinggi. Menang -> bekal seperti biasa + 1..2 ore jarahan. */
int mulaiEncounterTambang(Player *p, int tingkat) {
    static const char *NAMA_SEDANG[2] = { "Kalong Gua Raksasa", "Laba-laba Batu" };
    static const char *NAMA_TINGGI[2] = { "Golem Batu", "Penjaga Tambang Terkutuk" };
    Target t;
    int menangnya, i, n;
    memset(&t, 0, sizeof t);
    t.jenis = TARGET_MUSUH; t.tingkat = -1;
    if (tingkat >= 2) {
        strcpy(t.nama, NAMA_TINGGI[acak(0, 1)]);
        t.hp = acak(80, 105) + p->umur * 2 / 5;
        t.kekuatan = acak(9, 13) + p->umur / 20;
        t.kondisi = KONDISI_NORMAL;
    } else {
        int r = acak(1, 3);
        strcpy(t.nama, NAMA_SEDANG[acak(0, 1)]);
        t.hp = acak(45, 60);
        t.kekuatan = acak(5, 8);
        t.kondisi = r == 2 ? KONDISI_TERLUKA : r == 3 ? KONDISI_SAKIT : KONDISI_NORMAL;
        if (r == 2) t.hp /= 2;
        t.hp += p->umur * 2 / 5;
        t.kekuatan += p->umur / 20;
    }
    t.hpMaks = t.hp;
    gfx_battle_begin(t.nama, GFX_TARGET_MUSUH, -1, t.hp);
    printf("\n%s menghadangku di kegelapan tambang!\n", t.nama);
    catat("%s menghadangku di dalam tambang.", t.nama);
    menangnya = jalankanEncounter(p, &t);
    if (menangnya) {
        n = tingkat >= 2 ? 2 : 1;
        for (i = 0; i < n; i++) { int k = acak(0, JUMLAH_EQ - 1); p->bahan[k]++; printf("Dari sisa tubuhnya aku mengambil 1 %s.\n", NAMA_BAHAN[k]); }
        catatSambung(" Aku menang dan melanjutkan menambang.");
    } else if (p->stat[STAT_KESEHATAN] > 0) catatSambung(" Aku keluar dari tambang dengan selamat.");
    else catatSambung(" Aku tumbang di dalam tambang.");
    gfx_battle_end();
    return menangnya;
}

void mulaiBoss(Player *p, int tingkat) {
    Target t;
    memset(&t, 0, sizeof t);
    strcpy(t.nama, NAMA_BOSS[tingkat]);
    t.jenis = TARGET_BOSS; t.tingkat = tingkat;
    t.hp = t.hpMaks = HP_BOSS[tingkat];
    t.kekuatan = KEKUATAN_BOSS[tingkat];
    gfx_battle_begin(t.nama, GFX_TARGET_BOSS, tingkat, t.hp);
    gfx_event(GFX_EV_BOSS_INTRO, tingkat, 0);
    printf("\n!!! %s menghadangku !!! Tidak ada jalan kabur.\n", t.nama);
    catat("%s menghadangku. Tidak ada jalan kabur.", t.nama);
    if (jalankanEncounter(p, &t)) {
        printf("Aku mengalahkan %s!\n", t.nama);
        catatSambung(" Aku mengalahkannya.");
        ubahStat(p, STAT_REPUTASI, 10);
        ubahStat(p, STAT_KEKAYAAN, 10);
        setFlag(p, FLG_BOS1 + (tingkat < 3 ? tingkat : 2));
    }
    gfx_battle_end();
}
