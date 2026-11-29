#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "outcome.h"
#include "util.h"

#define BIAYA_HIDUP 3
#define PEMULIHAN_TAHUNAN 10
#define BONUS_RISIKO (-15)     /* aksi berisiko: peluang untung turun ke ~50% */
#define HARGA_BAHAN 5
#define HARGA_MEMBERSHIP 40
#define HARGA_RAKIT 10
#define BAHAN_PER_EQ 3
#define MAXAKSI 512
#define MAXSTK 6
#define LOK_JUMLAH 4

enum { SC_PROLOG, SC_HUB, SC_NODE, SC_PASAR, SC_TOKO, SC_TEMPA, SC_RAMUAN, SC_COMBAT };
enum { KD_AKSI, KD_SP };
enum { SP_LANJUT = 1, SP_PASAR, SP_TAS, SP_KEMBALI, SP_AMAN,
       SP_PASAR_TOKO, SP_PASAR_TEMPA, SP_PASAR_KELUAR, SP_TOKO_KELUAR, SP_TEMPA_KELUAR,
       SP_RAMUAN_BATAL, SP_C_SERANG, SP_C_AKSI, SP_C_ASESMEN, SP_C_KABUR, SP_C_ITEM,
       SP_BELI = 100,      /* +0..8: 5 ramuan, 3 bahan, membership */
       SP_TEMPA = 120,     /* +0..2: equipment */
       SP_PAKAI = 130 };   /* +0..4: ramuan */
enum { K_NORMAL, K_TERLUKA, K_SAKIT, K_KESULITAN };

/* ---------- Data tetap ---------- */
static const char *LBL[JUMLAH_STAT] = { "Kesehatan", "Mental", "Emas", "Reputasi" };
static const int HARGA_UPGRADE[3] = { 15, 30, 50 };
static const char *LOKASI[LOK_JUMLAH] = { "hutan", "jalan desa", "tepi sungai", "gerbang kota" };
static const char *MUSUH_NAMA[3] = { "Serigala Lapar", "Bandit Jalanan", "Beruang Hutan" };
static const char *BOSS_NAMA[3] = { "Penjaga Perbatasan", "Penguasa Reruntuhan", "Bayangan Abadi" };
static const int BOSS_HP[3] = { 60, 100, 150 }, BOSS_KUAT[3] = { 5, 7, 10 };
static const char *KONDISI_TXT[4] = { "tampak sehat dan tidak terburu-buru.", "memiliki luka terbuka, geraknya melambat.",
    "terbatuk dan lemas, jelas sedang sakit.", "kesulitan menjual dagangannya dan butuh pembeli." };
static const char *CUACA_TXT[JUMLAH_CUACA] = { "cerah", "gerimis", "berkabut", "berangin", "dingin menusuk", "terik" };
static const int CUACA_BONUS[JUMLAH_CUACA] = { 3, -2, -3, 0, -2, -2 };
static const int CUACA_BOBOT[JUMLAH_CUACA] = { 30, 15, 10, 15, 15, 15 };
static const char *PERK_TXT[JUMLAH_JALUR] = {
    "seranganku makin berat.", "ramuanku lebih manjur dan tubuhku lebih cepat pulih.",
    "pikiranku lebih tajam saat menimbang nasib.", "aku mendapat harga lebih baik di pasar.",
    "aku lebih lincah menghindar dan tahan cuaca buruk.", "nasibku terasa dijaga sesuatu yang tak terlihat."
};

/* ---------- Status ---------- */
typedef struct { char nama[24]; int pedagang, boss, tier, kondisi, hp, kuat; } Target;

Player pl;
Journal jr;
Opt opts[MAXOPT];
int nopt;
int hari = 1, cuaca = CUACA_CERAH, bg = BG_PERBATASAN;
Ending hasil = ENDING_NONE;

static const Aksi *ALL[MAXAKSI];
static unsigned char punyaAnak[MAXAKSI], dipakai[MAXAKSI];
static int hariPakai[MAXAKSI];
static int nall, dayId;
static int scene, stk[MAXSTK], sp, ramuanBack, dayFresh, bossDone, assessed;
static Target tg;
static char note[200];

static void masukHub(void);
static void masukNode(int idx, const char *lead);
static void akhirAksi(void);
static void startCombat(int boss);
static void bangunOpsi(void);

/* ---------- Penulis buku ---------- */
static void para(const char *fmt, ...) {              /* paragraf baru */
    char b[700];
    va_list ap;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    jurnalTulis(&jr, "%s", b);
}
static void baris(const char *fmt, ...) {             /* baris baru dalam paragraf yang sama */
    char b[700];
    va_list ap;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    jurnalSambung(&jr, "\n%s", b);
}
static void sambung(const char *fmt, ...) {           /* lanjutan kalimat yang sama */
    char b[700];
    va_list ap;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    jurnalSambung(&jr, "%s", b);
}
static void noteAdd(const char *fmt, ...) {
    char b[64];
    size_t n = strlen(note);
    va_list ap;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    snprintf(note + n, sizeof note - n, "%s%s", n ? ", " : "", b);
}
static void chg(int st, int d) {
    if (st < 0 || st >= JUMLAH_STAT || !d) return;
    ubahStat(&pl, st, d);
    noteAdd("%s %+d", LBL[st], d);
}

const char *namaCuaca(int c) { return CUACA_TXT[batasi(c, 0, JUMLAH_CUACA - 1)]; }
int gameSelesai(void) { return hasil != ENDING_NONE; }

/* ---------- Tingkat jalur dan bonusnya ---------- */
static int tier(int j) {                              /* 0..3: jumlah flag milestone jalur j */
    int k, t = 0;
    for (k = 0; k < 3; k++) t += punyaFlag(&pl, FLG_PEDANG1 + 3 * j + k);
    return t;
}
static int kr(void) { return karmaEfektif(&pl) + 3 * tier(JALUR_LENTERA); }
static int cuacaBonus(void) {
    int b = CUACA_BONUS[cuaca];
    return (b < 0 && tier(JALUR_LANGKAH) >= 2) ? 0 : b;
}
static int bonusUmum(void) { return cuacaBonus() + 2 * tier(JALUR_KERTAS); }
static int harga(int dasar) { int h = dasar - tier(JALUR_KANTONG); return h < 1 ? 1 : h; }

static int bayar(int hrg) {                           /* belanja tidak boleh membuat emas 0 (= gagal) */
    if (pl.stat[STAT_KEKAYAAN] <= hrg) { baris("Gram emasku tidak cukup."); return 0; }
    ubahStat(&pl, STAT_KEKAYAAN, -hrg);
    return 1;
}

/* ---------- Syarat kemunculan ---------- */
static int syarat(int idx) {
    const Aksi *a = ALL[idx];
    if (pl.umur < a->minAge) return 0;
    if (a->perluFlag >= 0 && !punyaFlag(&pl, a->perluFlag)) return 0;
    if (a->tolakFlag >= 0 && punyaFlag(&pl, a->tolakFlag)) return 0;
    if (a->sekali && dipakai[idx]) return 0;
    if (cuaca < a->cuacaMin || cuaca > a->cuacaMaks) return 0;
    if (a->energi == 0 && a->mode != M_CERITA && hariPakai[idx] == dayId) return 0;  /* gratis: sekali sehari */
    return 1;
}

static int adaAnak(int id, int depth);
static int muncul(int idx, int depth) {
    const Aksi *a = ALL[idx];
    if (!syarat(idx) || pl.energi < a->energi) return 0;
    if (punyaAnak[idx] && depth < 4 && !adaAnak(a->id, depth + 1)) return 0;   /* simpul tanpa isi disembunyikan */
    return 1;
}
static int adaAnak(int id, int depth) {
    int i;
    for (i = 0; i < nall; i++)
        if (ALL[i]->induk == id && muncul(i, depth)) return 1;
    return 0;
}

static int adaAksi(void) {                            /* masih ada yang bisa dilakukan hari ini? */
    int i;
    if (pl.umur >= 11 && pl.energi >= 1) return 1;    /* pasar */
    for (i = 0; i < nall; i++)
        if (ALL[i]->induk == INDUK_PAGI && ALL[i]->energi > 0 && muncul(i, 0)) return 1;
    return 0;
}

/* ---------- Tanda status otomatis ---------- */
static void refreshFlags(void) {
    if (pl.stat[STAT_KESEHATAN] <= 30) setFlag(&pl, FLG_LUKA_BERAT);
    else if (pl.stat[STAT_KESEHATAN] >= 55) clearFlag(&pl, FLG_LUKA_BERAT);
    if (pl.stat[STAT_REPUTASI] >= 60) setFlag(&pl, FLG_TENAR);
    else if (pl.stat[STAT_REPUTASI] <= 40) clearFlag(&pl, FLG_TENAR);
}

/* ---------- Hasil aksi ---------- */
static int ramuanAcak(void) {
    int r = acak(1, 100);
    if (r <= 40) return RAMUAN_HEAL;
    if (r <= 60) return RAMUAN_SEGAR;
    if (r <= 80) return RAMUAN_TENANG;
    return r <= 90 ? RAMUAN_DMG : RAMUAN_KARMA;
}

static void jarahan(const Aksi *a) {
    int n, i;
    switch (a->loot) {
    case L_RAMUAN:
    case L_RAMUAN_BAHAN:
        n = a->loot == L_RAMUAN_BAHAN ? acak(1, 2) : 1;
        i = ramuanAcak();
        pl.ramuan[i] += n; noteAdd("%s +%d", NAMA_RAMUAN[i], n);
        if (a->loot == L_RAMUAN_BAHAN && acak(0, 1)) {
            i = acak(0, JUMLAH_EQ - 1); pl.bahan[i]++; noteAdd("%s +1", NAMA_BAHAN[i]);
        }
        break;
    case L_BAHAN:
        i = acak(0, JUMLAH_EQ - 1); n = acak(1, 2);
        pl.bahan[i] += n; noteAdd("%s +%d", NAMA_BAHAN[i], n);
        break;
    case L_EMAS:
        n = acak(3, 8); ubahStat(&pl, STAT_KEKAYAAN, n); noteAdd("emas +%d", n);
        break;
    default: break;
    }
}

static void flagBaru(int flag) {                      /* umumkan kenaikan tingkat jalur */
    int j, t;
    if (flag < FLG_PEDANG1 || flag > FLG_LENTERA3) return;
    j = (flag - FLG_PEDANG1) / 3;
    t = tier(j);
    baris("* %s naik ke tingkat %d: %s", NAMA_JALUR[j], t, PERK_TXT[j]);
}

static void selesaikan(const Aksi *a) {              /* hasil aksi non-cerita */
    int bonus = (a->mode == M_RISIKO ? BONUS_RISIKO : 0) + bonusUmum();
    Outcome o = a->mode == M_PASTI ? OUT_UNTUNG : tentukanOutcome(kr(), bonus);
    int sukses = a->mode == M_RISIKO ? outcomeBagus(o) : 1;
    int i;
    for (i = 0; i < 2; i++) {
        if (!sukses) chg(a->bad[i].stat, a->bad[i].lo);
        else chg(a->e[i].stat, a->e[i].lo + (a->e[i].hi - a->e[i].lo) * (4 - (int)o) / 4);
    }
    if (a->karma) { ubahKarma(&pl, a->karma); noteAdd("Karma %+d", a->karma); }
    if (a->jalur >= 0 && a->bobot) { tambahJalur(&pl, a->jalur, a->bobot); noteAdd("%s +%d", JALUR_SINGKAT[a->jalur], a->bobot); }
    if (a->loot && outcomeBagus(o)) jarahan(a);
    if (a->lanjut && *a->lanjut) sambung(" %s", a->lanjut);
    if (a->mode == M_RISIKO && !sukses) sambung(" Kali ini nasib tidak berpihak padaku.");
    if (*note) {
        if (a->mode == M_PASTI) baris("[%s]", note);
        else baris("[%s: %s]", namaOutcome(o), note);
    }
    if (sukses && a->beriFlag >= 0 && !punyaFlag(&pl, a->beriFlag)) { setFlag(&pl, a->beriFlag); flagBaru(a->beriFlag); }
}

/* ---------- Combat ---------- */
static void giliranMusuh(void) {
    int dmg = tg.kuat + acak(0, 3) - efekEq(&pl, EQ_ZIRAH);
    if (dmg < 1) dmg = 1;
    ubahStat(&pl, STAT_KESEHATAN, -dmg);
    baris("%s menyerangku: Kesehatan -%d.", tg.nama, dmg);
}

static int serang(void) {
    int dmg;
    if (tg.pedagang) {
        baris("Aku merampok pedagang itu! Hartaku bertambah, namaku tercoreng.");
        ubahStat(&pl, STAT_KEKAYAAN, 8); ubahStat(&pl, STAT_REPUTASI, -10); ubahKarma(&pl, -10);
        return 1;
    }
    dmg = acak(8, 14) + efekEq(&pl, EQ_PEDANG) + 3 * tier(JALUR_PEDANG) + (pl.buffDmg ? 6 : 0);
    if (assessed && (tg.kondisi == K_TERLUKA || tg.kondisi == K_SAKIT)) {
        dmg += 6;
        baris("Aku menyerang celah kelemahannya!");
    }
    tg.hp -= dmg;
    baris("Seranganku menimbulkan %d damage.", dmg);
    if (tg.hp <= 0) {
        baris("%s tumbang. Aku menjarah sedikit bekal.", tg.nama);
        ubahStat(&pl, STAT_KEKAYAAN, 5); ubahStat(&pl, STAT_REPUTASI, 3);
        return 1;
    }
    return 0;
}

static int negosiasi(void) {
    int bonus = (assessed && tg.kondisi == K_KESULITAN) ? 20 : 0, untung;
    Outcome o;
    if (tg.pedagang) bonus += 3 * tier(JALUR_KANTONG);
    o = tentukanOutcome(kr(), bonus + bonusUmum());
    baris("Hasil negosiasi: %s.", namaOutcome(o));
    if (tg.pedagang) {
        untung = deltaOutcome(o) + (bonus >= 20 ? 5 : 0);
        ubahStat(&pl, STAT_KEKAYAAN, untung);
        if (untung > 0) ubahKarma(&pl, 1);
        sambung(" Transaksi selesai (emas %+d).", untung);
        return 1;
    }
    if (outcomeBagus(o)) {
        sambung(" %s mengurungkan niatnya dan pergi.", tg.nama);
        ubahStat(&pl, STAT_REPUTASI, 2); ubahKarma(&pl, 2);
        return 1;
    }
    sambung(" %s tidak menggubris bicaraku.", tg.nama);
    return 0;
}

static int kabur(void) {
    if (tg.pedagang) { baris("Aku pergi begitu saja."); return 1; }
    if (tentukanOutcome(kr(), bonusUmum() + 15 * tier(JALUR_LANGKAH)) <= OUT_NETRAL) { baris("Aku berhasil kabur."); return 1; }
    baris("Aku gagal kabur!");
    return 0;
}

static void endCombat(void) {
    if (tg.boss) {
        ubahStat(&pl, STAT_REPUTASI, 10); ubahStat(&pl, STAT_KEKAYAAN, 10);
        setFlag(&pl, FLG_BOS1 + tg.tier);
        baris("Aku mengalahkan %s! (Reputasi +10, emas +10)", tg.nama);
        if (tg.tier == 0) baris("Bantuan berakhir. Selamat datang di permainan yang sebenarnya.");
    }
    pl.buffDmg = 0;
    bg = BG_PERBATASAN;
    akhirAksi();
}

static void stepCombat(int id) {
    int done = 0;
    switch (id) {
    case SP_C_SERANG:  done = serang(); break;
    case SP_C_AKSI:    done = negosiasi(); break;
    case SP_C_ASESMEN: assessed = 1; baris("Aku mengamati: %s %s", tg.nama, KONDISI_TXT[tg.kondisi]); break;
    case SP_C_KABUR:   done = kabur(); break;
    }
    if (done) { endCombat(); return; }
    if (!tg.pedagang) giliranMusuh();
    scene = SC_COMBAT;
    bangunOpsi();
}

static void startCombat(int boss) {                   /* boss: -1 = encounter acak, 0..2 = tingkat boss */
    int r;
    assessed = 0;
    memset(&tg, 0, sizeof tg);
    if (boss >= 0) {
        strcpy(tg.nama, BOSS_NAMA[boss]);
        tg.boss = 1; tg.tier = boss; tg.hp = BOSS_HP[boss]; tg.kuat = BOSS_KUAT[boss];
        baris("Angin mendadak berat - %s menghadang jalanku di umur %d!", tg.nama, pl.umur);
    } else {
        if (acak(1, 100) <= 60) {
            strcpy(tg.nama, MUSUH_NAMA[acak(0, 2)]);
            tg.hp = acak(25, 40); tg.kuat = acak(3, 6);
            r = acak(1, 3);
            tg.kondisi = r == 2 ? K_TERLUKA : r == 3 ? K_SAKIT : K_NORMAL;
            if (r == 2) tg.hp /= 2;
        } else {
            strcpy(tg.nama, "Pedagang Keliling");
            tg.pedagang = 1; tg.hp = 20;
            tg.kondisi = acak(1, 3) <= 2 ? K_KESULITAN : K_NORMAL;
        }
        baris("Aku berhadapan dengan %s di %s, apa yang ingin kulakukan?", tg.nama, LOKASI[acak(0, LOK_JUMLAH - 1)]);
    }
    bg = BG_BAHAYA;
    scene = SC_COMBAT;
    sp = 0;
    bangunOpsi();
}

/* ---------- Pasar, bengkel, tas ---------- */
static int bolehRamuan(int i, int combat) {
    if (pl.ramuan[i] <= 0) return 0;
    if (i == RAMUAN_DMG) return combat;
    if (i == RAMUAN_SEGAR) return !combat;
    return 1;
}
static int punyaRamuan(int combat) {
    int i;
    for (i = 0; i < JUMLAH_RAMUAN; i++) if (bolehRamuan(i, combat)) return 1;
    return 0;
}

static void minum(int i) {
    int n;
    pl.ramuan[i]--;
    switch (i) {
    case RAMUAN_HEAL:
        n = 20 + 5 * tier(JALUR_AKAR);
        ubahStat(&pl, STAT_KESEHATAN, n); baris("Aku meneguknya. Kesehatan +%d.", n); break;
    case RAMUAN_DMG:
        pl.buffDmg = 1; baris("Aku meneguknya. Seranganku menguat selama pertarungan ini."); break;
    case RAMUAN_KARMA:
        pl.buffKarma = 10; baris("Aku meneguknya. Keberuntunganku naik sampai akhir hari."); break;
    case RAMUAN_SEGAR:
        n = pl.energiMaks - pl.energi; if (n > 2) n = 2;
        pl.energi += n; baris("Aku meneguknya. Tenagaku pulih (energi +%d).", n); break;
    default:
        ubahStat(&pl, STAT_MENTAL, 20); baris("Aku meneguknya. Pikiranku tenang (Mental +20)."); break;
    }
}

static void stepToko(int k) {
    if (k < JUMLAH_RAMUAN) {
        if (bayar(harga(HARGA_RAMUAN[k]))) { pl.ramuan[k]++; baris("Aku membeli %s.", NAMA_RAMUAN[k]); }
    } else if (k < JUMLAH_RAMUAN + JUMLAH_EQ) {
        if (bayar(harga(HARGA_BAHAN))) { pl.bahan[k - JUMLAH_RAMUAN]++; baris("Aku membeli %s.", NAMA_BAHAN[k - JUMLAH_RAMUAN]); }
    } else if (pl.bonusEnergi) {
        baris("Aku sudah menjadi anggota.");
    } else if (bayar(HARGA_MEMBERSHIP)) {
        pl.bonusEnergi = BONUS_MEMBERSHIP;
        baris("Aku resmi anggota pelatihan. Energi harianku naik mulai besok.");
    }
    scene = SC_TOKO; bangunOpsi();
}

static void stepTempa(int i) {
    int lv = pl.levelEq[i];
    if (lv < 0) {
        if (pl.bahan[i] < BAHAN_PER_EQ) baris("Bahanku kurang.");
        else if (bayar(HARGA_RAKIT)) {
            pl.bahan[i] -= BAHAN_PER_EQ; pl.levelEq[i] = 0;
            baris("%s selesai dirakit!", NAMA_EQ[i]);
        }
    } else if (lv < 3) {
        if (bayar(HARGA_UPGRADE[lv])) { pl.levelEq[i]++; baris("%s naik ke Lv%d!", NAMA_EQ[i], lv + 1); }
    } else baris("%s sudah mencapai level maksimal.", NAMA_EQ[i]);
    scene = SC_TEMPA; bangunOpsi();
}

/* ---------- Alur hari dan tahun ---------- */
static void akhiriGame(Ending e) {
    int j;
    hasil = e; nopt = 0; sp = 0;
    bg = e <= ENDING_GAGAL_MISKIN ? BG_BAHAYA : e >= ENDING_JALUR_AWAL ? BG_PUNCAK : BG_SUNGAI;
    para("========== TAMAT ==========");
    baris("%s", namaEnding(e));
    baris("%s", teksEnding(e));
    jurnalSambung(&jr, "\n\nUmur %d. Kesehatan %d, Mental %d, emas %d, Reputasi %d.",
                  pl.umur, pl.stat[STAT_KESEHATAN], pl.stat[STAT_MENTAL], pl.stat[STAT_KEKAYAAN], pl.stat[STAT_REPUTASI]);
    jurnalSambung(&jr, "\nJalur hidupku:");
    for (j = 0; j < JUMLAH_JALUR; j++)
        jurnalSambung(&jr, " %s %d (tingkat %d)%s", JALUR_SINGKAT[j], jalurPoin(&pl, j), tier(j), j + 1 < JUMLAH_JALUR ? "," : ".");
    if (e >= ENDING_JALUR_AWAL) {
        j = jalurKedua(pl.jalur, e - ENDING_JALUR_AWAL);
        if (j != JALUR_NONE && pl.jalur[j] >= 12)
            jurnalSambung(&jr, "\nDi dalam diriku juga hidup %s.", JALUR_SIFAT[j]);
    }
}

static int rollCuaca(void) {
    int i, tot = 0, r;
    for (i = 0; i < JUMLAH_CUACA; i++) tot += CUACA_BOBOT[i];
    r = acak(1, tot);
    for (i = 0; i < JUMLAH_CUACA; i++) if ((r -= CUACA_BOBOT[i]) <= 0) return i;
    return CUACA_CERAH;
}

static void masukAcak(void) {
    int i, w[MAXAKSI], tot = 0, r, pick = -1;
    for (i = 0; i < nall; i++) {
        w[i] = 0;
        if (ALL[i]->induk == INDUK_ACAK && muncul(i, 0)) { w[i] = ALL[i]->perluFlag >= 0 ? 3 : 1; tot += w[i]; }
    }
    if (!tot) { para("Umur %d, hari ke-%d. Cuaca %s. Hari ini berlalu tenang.", pl.umur, hari, CUACA_TXT[cuaca]); akhirAksi(); return; }
    r = acak(1, tot);
    for (i = 0; i < nall; i++) if (w[i] && (r -= w[i]) <= 0) { pick = i; break; }
    para("Umur %d, hari ke-%d. Cuaca %s. %s", pl.umur, hari, CUACA_TXT[cuaca], ALL[pick]->lanjut);
    baris("Aku akan...");
    bg = ALL[pick]->bg;
    stk[0] = pick; sp = 1;
    scene = SC_NODE;
    bangunOpsi();
}

static void hariBaru(void) {
    dayId++;
    cuaca = rollCuaca();
    resetEnergiHarian(&pl);
    dayFresh = 1; sp = 0;
    if (hari <= 3) { bg = pl.umur <= 5 ? BG_PERBATASAN : BG_DESA; masukHub(); }
    else masukAcak();
}

static void yearEnd(void) {
    static const int UMUR_BOSS[3] = { 16, 46, 86 };
    int b, pulih;
    Ending e;
    for (b = 0; b < 3; b++)
        if (pl.umur == UMUR_BOSS[b] && !bossDone) { bossDone = 1; startCombat(b); return; }
    pulih = PEMULIHAN_TAHUNAN + 2 * tier(JALUR_AKAR);
    ubahStat(&pl, STAT_KEKAYAAN, -BIAYA_HIDUP);
    ubahStat(&pl, STAT_KESEHATAN, pulih);
    if (tier(JALUR_LENTERA)) ubahStat(&pl, STAT_MENTAL, 3 * tier(JALUR_LENTERA));
    baris("Akhir tahun: biaya hidup %d gram emas, Kesehatan +%d (pulih).", BIAYA_HIDUP, pulih);
    e = cekGagal(&pl);
    if (e == ENDING_NONE) { pl.umur += pl.umur < UMUR_DEWASA ? 5 : 10; e = cekMenang(&pl); }
    if (e != ENDING_NONE) { akhiriGame(e); return; }
    hari = 1; bossDone = 0;
    hariBaru();
}

static void selesaiHari(void) {
    if (hari <= 5) hari++;                            /* hari 6 = fase akhir tahun (boss, biaya hidup) */
    if (hari > 5) { yearEnd(); return; }
    hariBaru();
}

static void akhirAksi(void) {                         /* aksi selesai: lanjut hari yang sama atau ganti hari */
    sp = 0;
    if (hari <= 3 && adaAksi()) masukHub();
    else selesaiHari();
}

/* ---------- Pilihan kartu ---------- */
static void addOpt(int kind, int arg, int vibe, const char *fmt, ...) {
    va_list ap;
    if (nopt >= MAXOPT) return;
    va_start(ap, fmt); vsnprintf(opts[nopt].label, sizeof opts[0].label, fmt, ap); va_end(ap);
    opts[nopt].kind = kind; opts[nopt].arg = arg; opts[nopt].vibe = vibe; nopt++;
}

static int bobotHub(const Aksi *a, int dom, int kedua) {
    int w = 4;
    if (a->jalur >= 0) {
        w += jalurPoin(&pl, a->jalur) / 3;
        if (a->jalur == dom) w += 4;
        else if (a->jalur == kedua) w += 2;
    } else {
        w -= (pl.umur - a->minAge) / 10;              /* kegiatan kanak-kanak makin jarang muncul */
    }
    return w < 1 ? 1 : w;
}

static void bangunHub(void) {
    int idx[MAXAKSI], w[MAXAKSI], n = 0, i, tot, r, k;
    int dom = jalurDominan(pl.jalur), kedua = dom == JALUR_NONE ? JALUR_NONE : jalurKedua(pl.jalur, dom);
    for (i = 0; i < nall; i++)
        if (ALL[i]->induk == INDUK_PAGI && muncul(i, 0)) { idx[n] = i; w[n] = bobotHub(ALL[i], dom, kedua); n++; }
    while (n > 0) {                                   /* urutan acak berbobot: afinitas jalur maju ke depan */
        for (tot = 0, i = 0; i < n; i++) tot += w[i];
        r = acak(1, tot);
        for (k = 0; k < n - 1; k++) { if ((r -= w[k]) <= 0) break; }
        addOpt(KD_AKSI, idx[k], ALL[idx[k]]->vibe, "%s", ALL[idx[k]]->label);
        for (i = k; i < n - 1; i++) { idx[i] = idx[i + 1]; w[i] = w[i + 1]; }
        n--;
    }
    if (pl.umur >= 11 && pl.energi >= 1)
        addOpt(KD_SP, SP_PASAR, VIBE_KERJA, "mampir ke pasar dan bengkel pandai besi.");
    if (punyaRamuan(0))
        addOpt(KD_SP, SP_TAS, VIBE_BERKAH, "membuka tas kecilku dan meneguk ramuan yang kusimpan.");
}

static void bangunNode(void) {
    int i, id = ALL[stk[sp - 1]]->induk, parentId = ALL[stk[sp - 1]]->id;
    for (i = 0; i < nall; i++)
        if (ALL[i]->induk == parentId && muncul(i, 0))
            addOpt(KD_AKSI, i, ALL[i]->vibe, "%s", ALL[i]->label);
    if (id == INDUK_PAGI || id >= 0)
        addOpt(KD_SP, SP_KEMBALI, VIBE_TENANG, "kembali ke jalan semula.");
    if (!nopt) addOpt(KD_SP, SP_AMAN, VIBE_TENANG, "melanjutkan hariku.");
}

static void bangunOpsi(void) {
    int i, lv;
    nopt = 0;
    switch (scene) {
    case SC_PROLOG: addOpt(KD_SP, SP_LANJUT, VIBE_TENANG, "Lanjut ke Umur 1."); break;
    case SC_HUB:    bangunHub(); break;
    case SC_NODE:   bangunNode(); break;
    case SC_PASAR:
        addOpt(KD_SP, SP_PASAR_TOKO, VIBE_KERJA, "masuk ke toko.");
        addOpt(KD_SP, SP_PASAR_TEMPA, VIBE_KERJA, "mampir ke bengkel pandai besi.");
        addOpt(KD_SP, SP_PASAR_KELUAR, VIBE_TENANG, "pergi meninggalkan pasar.");
        break;
    case SC_TOKO:
        for (i = 0; i < JUMLAH_RAMUAN; i++)
            addOpt(KD_SP, SP_BELI + i, VIBE_BERKAH, "membeli %s (%d g, punya %d).", NAMA_RAMUAN[i], harga(HARGA_RAMUAN[i]), pl.ramuan[i]);
        for (i = 0; i < JUMLAH_EQ; i++)
            addOpt(KD_SP, SP_BELI + JUMLAH_RAMUAN + i, VIBE_KERJA, "membeli %s (%d g, punya %d).", NAMA_BAHAN[i], harga(HARGA_BAHAN), pl.bahan[i]);
        addOpt(KD_SP, SP_BELI + JUMLAH_RAMUAN + JUMLAH_EQ, VIBE_KERJA, "mendaftar Membership Pelatihan (energi +%d, %d g)%s.",
               BONUS_MEMBERSHIP, HARGA_MEMBERSHIP, pl.bonusEnergi ? " [dimiliki]" : "");
        addOpt(KD_SP, SP_TOKO_KELUAR, VIBE_TENANG, "selesai berbelanja.");
        break;
    case SC_TEMPA:
        for (i = 0; i < JUMLAH_EQ; i++) {
            lv = pl.levelEq[i];
            if (lv < 0) addOpt(KD_SP, SP_TEMPA + i, VIBE_TARUNG, "merakit %s (%d %s, punya %d) - %d g.",
                               NAMA_EQ[i], BAHAN_PER_EQ, NAMA_BAHAN[i], pl.bahan[i], HARGA_RAKIT);
            else if (lv < 3) addOpt(KD_SP, SP_TEMPA + i, VIBE_TARUNG, "meningkatkan %s Lv%d ke Lv%d - %d g.",
                                    NAMA_EQ[i], lv, lv + 1, HARGA_UPGRADE[lv]);
            else addOpt(KD_SP, SP_TEMPA + i, VIBE_BERKAH, "melihat %s Lv3 (maksimal).", NAMA_EQ[i]);
        }
        addOpt(KD_SP, SP_TEMPA_KELUAR, VIBE_TENANG, "meninggalkan bengkel.");
        break;
    case SC_RAMUAN:
        for (i = 0; i < JUMLAH_RAMUAN; i++)
            if (bolehRamuan(i, ramuanBack == SC_COMBAT)) addOpt(KD_SP, SP_PAKAI + i, VIBE_BERKAH, "%s (x%d).", NAMA_RAMUAN[i], pl.ramuan[i]);
        addOpt(KD_SP, SP_RAMUAN_BATAL, VIBE_TENANG, "Aku mengurungkan niat dan menutup tasku.");
        break;
    case SC_COMBAT:
        addOpt(KD_SP, SP_C_SERANG, VIBE_TARUNG, "Aku menyerang!");
        if (!tg.boss) addOpt(KD_SP, SP_C_AKSI, VIBE_WASPADA, "Aku mencoba berbicara.");
        if (punyaRamuan(1)) addOpt(KD_SP, SP_C_ITEM, VIBE_BERKAH, "Aku meraih ramuan di tasku.");
        if (!assessed) addOpt(KD_SP, SP_C_ASESMEN, VIBE_WASPADA, "Aku mengamati keadaannya baik-baik.");
        if (!tg.boss) addOpt(KD_SP, SP_C_KABUR, VIBE_WASPADA, "Aku berusaha kabur.");
        break;
    }
    if (!nopt) addOpt(KD_SP, SP_AMAN, VIBE_TENANG, "melanjutkan hariku.");   /* jaring pengaman */
}

static void masukHub(void) {
    scene = SC_HUB; sp = 0;
    if (dayFresh) {
        para("Aku sudah berumur %d, hari ke-%d. Cuaca %s. Pagi ini aku akan...", pl.umur, hari, CUACA_TXT[cuaca]);
        dayFresh = 0;
    } else baris("Tenagaku masih tersisa (%d). Selanjutnya aku akan...", pl.energi);
    bangunOpsi();
}

static void masukNode(int idx, const char *lead) {
    if (sp < MAXSTK) stk[sp++] = idx;
    scene = SC_NODE;
    if (lead) baris("%s", lead);
    bangunOpsi();
}

static int bukaSub(const Aksi *src) {
    int i, w[MAXAKSI], tot = 0, r, pick = -1;
    for (i = 0; i < nall; i++) {
        w[i] = 0;
        if (ALL[i]->induk == INDUK_SUB && muncul(i, 0)) { w[i] = ALL[i]->bg == src->bg ? 3 : 1; tot += w[i]; }
    }
    if (!tot) return 0;
    r = acak(1, tot);
    for (i = 0; i < nall; i++) if (w[i] && (r -= w[i]) <= 0) { pick = i; break; }
    baris("%s", ALL[pick]->lanjut);
    baris("Aku akan...");
    bg = ALL[pick]->bg;
    stk[0] = pick; sp = 1;
    scene = SC_NODE;
    bangunOpsi();
    return 1;
}

static void pilihAksi(int idx) {
    const Aksi *a = ALL[idx];
    bg = a->bg < JUMLAH_BG ? a->bg : bg;
    pakaiEnergi(&pl, a->energi);
    if (a->sekali) dipakai[idx] = 1;
    if (a->energi == 0 && a->mode != M_CERITA) hariPakai[idx] = dayId;
    sambung(" %s", a->label);

    if (a->mode == M_CERITA) {
        if (a->lanjut && *a->lanjut) sambung(" %s", a->lanjut);
        if (a->beriFlag >= 0 && !punyaFlag(&pl, a->beriFlag)) { setFlag(&pl, a->beriFlag); flagBaru(a->beriFlag); }
        if (punyaAnak[idx]) masukNode(idx, "Aku akan...");
        else akhirAksi();
        return;
    }
    selesaikan(a);
    if (a->enc && peluang(a->enc)) { startCombat(-1); return; }
    if (a->sub && peluang(a->sub) && bukaSub(a)) return;
    if (punyaAnak[idx] && adaAnak(a->id, 0)) { masukNode(idx, "Selanjutnya aku akan..."); return; }
    akhirAksi();
}

static void masukPasar(void) {
    scene = SC_PASAR; bg = BG_PASAR;
    baris("Aku tiba di pasar. Toko ada di satu sisi, bengkel pandai besi di sisi lain. Aku akan...");
    bangunOpsi();
}
static void masukToko(void) {
    scene = SC_TOKO;
    baris("Aku melihat-lihat dagangan. Aku punya %d gram emas. Aku akan...", pl.stat[STAT_KEKAYAAN]);
    bangunOpsi();
}
static void masukTempa(void) {
    scene = SC_TEMPA; bg = BG_TEMPAAN;
    baris("Percikan api menyambutku di bengkel. Aku punya %d gram emas. Aku akan...", pl.stat[STAT_KEKAYAAN]);
    bangunOpsi();
}

static void pilihSp(int arg, const char *label) {
    int id;
    switch (arg) {
    case SP_LANJUT: hari = 1; hariBaru(); return;
    case SP_AMAN:   akhirAksi(); return;
    case SP_PASAR:
        sambung(" %s", label); pakaiEnergi(&pl, 1); masukPasar(); return;
    case SP_TAS:
        sambung(" %s", label); ramuanBack = scene; scene = SC_RAMUAN;
        baris("Aku memeriksa isi tasku. Aku akan meneguk...");
        bangunOpsi(); return;
    case SP_KEMBALI:
        sambung(" %s", label);
        sp--;
        if (sp <= 0) { masukHub(); return; }
        scene = SC_NODE; baris("Aku akan..."); bangunOpsi(); return;
    case SP_PASAR_TOKO:  sambung(" %s", label); masukToko(); return;
    case SP_PASAR_TEMPA: sambung(" %s", label); masukTempa(); return;
    case SP_PASAR_KELUAR: sambung(" %s", label); akhirAksi(); return;
    case SP_TOKO_KELUAR: baris("Aku selesai berbelanja."); masukPasar(); return;
    case SP_TEMPA_KELUAR: baris("Aku meninggalkan bengkel."); masukPasar(); return;
    case SP_RAMUAN_BATAL:
        sambung(" %s", label);
        if (ramuanBack == SC_COMBAT) { scene = SC_COMBAT; bangunOpsi(); } else masukHub();
        return;
    case SP_C_ITEM:
        sambung(" %s", label); ramuanBack = SC_COMBAT; scene = SC_RAMUAN;
        bangunOpsi(); return;
    case SP_C_SERANG: case SP_C_AKSI: case SP_C_ASESMEN: case SP_C_KABUR:
        sambung(" %s", label); stepCombat(arg); return;
    }
    if (arg >= SP_PAKAI) {
        id = arg - SP_PAKAI;
        sambung(" %s", label);
        minum(id);
        if (ramuanBack == SC_COMBAT) {
            if (!tg.pedagang) giliranMusuh();         /* ramuan memakan giliran */
            scene = SC_COMBAT; bangunOpsi();
        } else masukHub();
        return;
    }
    if (arg >= SP_TEMPA) { stepTempa(arg - SP_TEMPA); return; }
    if (arg >= SP_BELI)  { stepToko(arg - SP_BELI); return; }
}

/* ---------- API ---------- */
void gameMulai(unsigned seed) {
    int i;
    srand(seed);
    inisialisasiPlayer(&pl);
    jurnalReset(&jr);
    memset(dipakai, 0, sizeof dipakai);
    memset(hariPakai, 0, sizeof hariPakai);
    memset(punyaAnak, 0, sizeof punyaAnak);
    nall = aksiTotal() < MAXAKSI ? aksiTotal() : MAXAKSI;
    for (i = 0; i < nall; i++) ALL[i] = aksiKe(i);
    for (i = 0; i < nall; i++) {
        int k;
        for (k = 0; k < nall; k++) if (ALL[k]->induk == ALL[i]->id) { punyaAnak[i] = 1; break; }
    }
    hasil = ENDING_NONE; hari = 1; cuaca = CUACA_CERAH; bg = BG_PERBATASAN;
    dayId = 0; sp = 0; bossDone = 0; dayFresh = 1; assessed = 0; nopt = 0;
    scene = SC_PROLOG;
}

void gameAwal(void) {
    para("Aku membuka mata di tepi hutan. Tanpa ingatan, tanpa nama, tanpa harta. Desa terdekat terlihat samar di kejauhan.");
    baris("[Tutorial] Tiap umur ada 3 Hari Aksi dan 2 Hari Acak. Tiap hari aku punya Energi untuk beberapa kegiatan, dan kegiatan yang kuulang menumbuhkan Jalur hidupku.");
    baris("Umur melompat +5 sampai 16, lalu +10. Ada yang menghadang di umur 16, 46, dan 86. Bertahan sampai 106, hidupku tamat. Seluruh hidupku tercatat di buku ini dan bisa kubaca ulang.");
    scene = SC_PROLOG;
    bangunOpsi();
}

void gamePilih(int i) {
    Opt o;
    Ending e;
    if (i < 0 || i >= nopt || hasil != ENDING_NONE) return;
    o = opts[i];
    note[0] = 0;
    if (o.kind == KD_AKSI) pilihAksi(o.arg);
    else pilihSp(o.arg, o.label);
    refreshFlags();
    if (hasil == ENDING_NONE) {
        e = cekGagal(&pl);
        if (e != ENDING_NONE) akhiriGame(e);
    }
}
