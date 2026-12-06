/* story.c — adapter mesin cerita V5.3 (registry aksi, simpul, sub-kejadian, flag, jalur, cuaca, jurnal)
 * di atas alur BLOCKING Kisah. Logika dipindah dari V5.3 game.c; perbedaan penting:
 *  - satu Player/dadu/energi milik Kisah (tentukanOutcome, pakaiEnergi);
 *  - encounter memakai combat Kisah (mulaiEncounter) sehingga animasi/audio/boss Kisah tetap utuh;
 *  - teks ditulis ke jurnal (permanen) dan ke layar (printf -> jembatan). */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "story.h"
#include "aksi.h"
#include "util.h"
#include "outcome.h"
#include "combat.h"
#include "ending.h"
#include "gfx/gfx.h"

#define MAXOPT 24
#define KARTU_HUB 4          /* kartu cerita yang ditampilkan per kunjungan hub */
#define BONUS_RISIKO (-15)

Journal jr;

static const char *CUACA_TXT[JUMLAH_CUACA] = { "cerah", "gerimis", "berkabut", "berangin", "dingin menusuk", "terik" };
static const int CUACA_BONUS[JUMLAH_CUACA] = { 3, -2, -3, 0, -2, -2 };
static const int CUACA_BOBOT[JUMLAH_CUACA] = { 30, 15, 10, 15, 15, 15 };
static const char *PERK_TXT[JUMLAH_JALUR] = {
    "seranganku makin berat.", "ramuanku lebih manjur dan tubuhku lebih cepat pulih.",
    "pikiranku lebih tajam saat menimbang nasib.", "aku mendapat harga lebih baik di pasar.",
    "aku lebih lincah menghindar dan tahan cuaca buruk.", "nasibku terasa dijaga sesuatu yang tak terlihat."
};

static Player *P;                                 /* pemain aktif (diset tiap entri publik) */
static const AksiCerita *ALL[MAXAKSI];
static int nall = 0;
static unsigned char punyaAnak[MAXAKSI], dipakai[MAXAKSI];
static int hariPakai[MAXAKSI];
static int dayId = 0, cuaca = CUACA_CERAH, hariKe = 1, jenisHari = 1;
static char note[160];
static char scr[1536];                            /* paragraf yang sedang disusun untuk layar */
static int aksiSelesai = 0, hubPertama = 1;
static unsigned char kena[MAXAKSI];               /* cakupan aksi yang pernah dijalankan (untuk uji) */

/* ---------- penulis: jurnal (permanen) + layar ---------- */
static void scrFlush(void) { if (scr[0]) { printf("%s\n", scr); scr[0] = 0; } }

static void para(const char *fmt, ...) {
    char b[1024]; va_list ap;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    jurnalTulis(&jr, "%s", b);
    gfx_journal_sync(jr.teks, jr.panjang);
    scrFlush(); salinTeks(scr, (int)sizeof scr, b);
}
static void baris(const char *fmt, ...) {
    char b[1024]; va_list ap;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    jurnalSambung(&jr, "\n%s", b);
    gfx_journal_sync(jr.teks, jr.panjang);
    scrFlush(); salinTeks(scr, (int)sizeof scr, b);
}
static void sambung(const char *fmt, ...) {
    char b[1024]; va_list ap;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    jurnalSambung(&jr, "%s", b);
    gfx_journal_sync(jr.teks, jr.panjang);
    tambahTeks(scr, (int)sizeof scr, b);
}
void storyCatat(const char *fmt, ...) {
    char b[1024]; va_list ap;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    jurnalTulis(&jr, "%s", b);
    gfx_journal_sync(jr.teks, jr.panjang);
}
static void noteAdd(const char *fmt, ...) {
    char b[64]; int n = (int)strlen(note); va_list ap;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    if (n + 1 >= (int)sizeof note) return;        /* penuh: catatan ringkas, tidak menulis di luar batas */
    snprintf(note + n, sizeof note - (size_t)n, "%s%s", n ? ", " : "", b);
}
static void chg(int st, int d) {
    if (st < 0 || st >= JUMLAH_STAT || !d) return;
    ubahStat(P, st, d);
    noteAdd("%s %+d", NAMA_STAT[st], d);
}

/* ---------- tingkat jalur dan bonusnya ---------- */
static int tier(int j) { return jalurTier(P, j); }
static int cuacaBonus(void) {
    int b = CUACA_BONUS[batasi(cuaca, 0, JUMLAH_CUACA - 1)];
    return (b < 0 && tier(JALUR_LANGKAH) >= 2) ? 0 : b;
}
static int bonusUmumP(void) { return cuacaBonus() + 2 * tier(JALUR_KERTAS); }
int storyBonusUmum(const Player *p) { Player *s = P; int r; P = (Player *)p; r = bonusUmumP(); P = s; return r; }
int storyHarga(const Player *p, int dasar) {
    int h = dasar - jalurTier(p, JALUR_KANTONG) - (punyaFlag(p, FLG_KAWAN_PASAR) ? KAWAN_PASAR_DISKON : 0);
    return h < 1 ? 1 : h;
}
int storyPulihTahunan(const Player *p) { return 2 * jalurTier(p, JALUR_AKAR) + (punyaFlag(p, FLG_KAWAN_DESA) ? KAWAN_DESA_PULIH : 0); }
int storyMentalTahunan(const Player *p) { return 3 * jalurTier(p, JALUR_LENTERA); }
int storyCuaca(void) { return cuaca; }
const char *storyNamaCuaca(int c) { return CUACA_TXT[batasi(c, 0, JUMLAH_CUACA - 1)]; }
int storyJumlahSekali(void) { int i, n = 0; for (i = 0; i < nall; i++) n += dipakai[i]; return n; }

/* ---------- syarat kemunculan ---------- */
static int syarat(int idx) {
    const AksiCerita *a = ALL[idx];
    if (P->umur < a->minAge) return 0;
    if (a->perluFlag >= 0 && !punyaFlag(P, a->perluFlag)) return 0;
    if (a->tolakFlag >= 0 && punyaFlag(P, a->tolakFlag)) return 0;
    if (a->sekali && dipakai[idx]) return 0;
    if (cuaca < a->cuacaMin || cuaca > a->cuacaMaks) return 0;
    if (a->energi == 0 && a->mode != M_CERITA && hariPakai[idx] == dayId) return 0;   /* gratis: sekali sehari */
    return 1;
}
static int adaAnak(int id, int depth);
static int muncul(int idx, int depth) {
    const AksiCerita *a = ALL[idx];
    if (!syarat(idx) || P->energi < a->energi) return 0;
    if (punyaAnak[idx] && depth < 4 && !adaAnak(a->id, depth + 1)) return 0;   /* simpul tanpa isi disembunyikan */
    return 1;
}
static int adaAnak(int id, int depth) {
    int i;
    for (i = 0; i < nall; i++) if (ALL[i]->induk == id && muncul(i, depth)) return 1;
    return 0;
}

static void refreshFlags(void) {
    if (P->stat[STAT_KESEHATAN] <= 30) setFlag(P, FLG_LUKA_BERAT);
    else if (P->stat[STAT_KESEHATAN] >= 55) clearFlag(P, FLG_LUKA_BERAT);
    if (P->stat[STAT_REPUTASI] >= 60) setFlag(P, FLG_TENAR);
    else if (P->stat[STAT_REPUTASI] <= 40) clearFlag(P, FLG_TENAR);
}

/* ---------- hasil aksi ---------- */
static int ramuanAcak(void) {
    int r = acak(1, 100);
    if (r <= 40) return RAMUAN_HEAL;
    if (r <= 60) return RAMUAN_SEGAR;
    if (r <= 80) return RAMUAN_TENANG;
    return r <= 90 ? RAMUAN_DMG : RAMUAN_KARMA;
}
static void notaItem(const char *nama, int masuk) {
    if (masuk > 0) noteAdd("%s +%d", nama, masuk);
    else noteAdd("%s (tas penuh)", nama);
}
static void jarahan(const AksiCerita *a) {
    int n, i;
    switch (a->loot) {
    case L_RAMUAN:
    case L_RAMUAN_BAHAN:
        n = a->loot == L_RAMUAN_BAHAN ? acak(1, 2) : 1;
        i = ramuanAcak();
        notaItem(NAMA_RAMUAN[i], tambahRamuan(P, i, n));
        if (a->loot == L_RAMUAN_BAHAN && acak(0, 1)) {
            i = acak(0, JUMLAH_EQ - 1);
            notaItem(NAMA_BAHAN[i], tambahBahan(P, i, 1));
        }
        break;
    case L_BAHAN:
        i = acak(0, JUMLAH_EQ - 1); n = acak(1, 2);
        notaItem(NAMA_BAHAN[i], tambahBahan(P, i, n));
        break;
    case L_EMAS:
        n = acak(3, 8); ubahStat(P, STAT_KEKAYAAN, n); noteAdd("emas +%d", n);
        break;
    default: break;
    }
}
static void flagBaru(int flag) {
    int j, t;
    if (flag == FLG_KAWAN_DESA)  { baris("* Warga desa kini menganggapku kawan: mereka merawatku lebih baik tiap akhir tahun (+%d pemulihan).", KAWAN_DESA_PULIH); return; }
    if (flag == FLG_KAWAN_HUTAN) { baris("* Hutan terasa lebih ramah: aku lebih mudah menghilang dari bahaya (kabur +%d).", KAWAN_HUTAN_KABUR); return; }
    if (flag == FLG_KAWAN_PASAR) { baris("* Para pedagang kini menganggapku kawan: harga di toko turun %d g.", KAWAN_PASAR_DISKON); return; }
    if (flag < FLG_PEDANG1 || flag > FLG_LENTERA3) return;
    j = (flag - FLG_PEDANG1) / 3;
    t = tier(j);
    baris("* %s naik ke tingkat %d: %s", NAMA_JALUR[j], t, PERK_TXT[j]);
    gfx_event(GFX_EV_ASSESS, 0, 0);                 /* kilau kecil: tanda kemajuan jalur */
}
static void selesaikan(const AksiCerita *a) {
    int bonus = (a->mode == M_RISIKO ? BONUS_RISIKO : 0) + bonusUmumP();
    Outcome o = a->mode == M_PASTI ? OUT_UNTUNG : tentukanOutcome(karmaEfektif(P), bonus);
    int sukses = a->mode == M_RISIKO ? outcomeBagus(o) : 1;
    int i;
    note[0] = 0;
    for (i = 0; i < 2; i++) {
        if (!sukses) chg(a->bad[i].stat, a->bad[i].lo);
        else chg(a->e[i].stat, a->e[i].lo + (a->e[i].hi - a->e[i].lo) * (4 - (int)o) / 4);
    }
    if (a->karma) { ubahKarma(P, a->karma); noteAdd("Karma %+d", a->karma); }
    if (a->jalur >= 0 && a->bobot) { tambahJalur(P, a->jalur, a->bobot); noteAdd("%s +%d", JALUR_SINGKAT[a->jalur], a->bobot); }
    if (a->loot && outcomeBagus(o)) jarahan(a);
    if (a->lanjut && *a->lanjut) sambung(" %s", a->lanjut);
    if (a->mode == M_RISIKO && !sukses) sambung(" Kali ini nasib tidak berpihak padaku.");
    if (*note) {
        if (a->mode == M_PASTI) baris("[%s]", note);
        else baris("[%s: %s]", namaOutcome(o), note);
    }
    if (sukses && a->beriFlag >= 0 && !punyaFlag(P, a->beriFlag)) { setFlag(P, a->beriFlag); flagBaru(a->beriFlag); }
}

/* ---------- menu (bacaAngka -> jembatan -> UI) ---------- */
typedef struct { int idx; char label[200]; } Opsi;
static Opsi opts[MAXOPT];
static int nopt = 0;

static void tambahOpsi(int idx, const char *label) {
    if (nopt >= MAXOPT) return;
    opts[nopt].idx = idx;
    salinTeks(opts[nopt].label, (int)sizeof opts[0].label, label);
    nopt++;
}
static int tampilOpsi(const char *kepala) {             /* mengembalikan indeks opsi terpilih (0..nopt-1) */
    int i;
    scrFlush();
    if (kepala && *kepala) printf("%s\n", kepala);
    for (i = 0; i < nopt; i++) printf("%d. %s\n", i + 1, opts[i].label);
    return bacaAngka(1, nopt) - 1;
}

static int bobotHub(const AksiCerita *a, int dom, int kedua) {
    int w = 4;
    if (a->jalur >= 0) {
        w += jalurPoin(P, a->jalur) / 3;
        if (a->jalur == dom) w += 4;
        else if (a->jalur == kedua) w += 2;
    } else {
        w -= (P->umur - a->minAge) / 10;                  /* kegiatan kanak-kanak makin jarang muncul */
    }
    return w < 1 ? 1 : w;
}

static int jalankan(int idx, int depth);

static int bukaSubKejadian(const AksiCerita *src, int depth);

/* Loop simpul: tampilkan anak-anak simpul `idx` sampai satu aksi selesai (1) atau pemain kembali (0). */
static int loopNode(int idx, const char *lead, int depth) {
    int i;
    if (idx < 0 || idx >= nall || depth >= MAXSTK) {
        if (depth >= MAXSTK) baris("Percabangan ini terlalu dalam untuk kuikuti; aku kembali ke jalan semula.");
        return 1;
    }
    if (lead && *lead) baris("%s", lead);
    else sambung(" Aku akan...");                      /* kalimat pengantar jurnal untuk kejadian acak / sub-kejadian */
    while (1) {
        int pilih, parentId = ALL[idx]->id;
        nopt = 0;
        for (i = 0; i < nall; i++)
            if (ALL[i]->induk == parentId && muncul(i, 0)) tambahOpsi(i, ALL[i]->label);
        tambahOpsi(-1, "kembali ke jalan semula.");
        pilih = tampilOpsi("Aku akan...");
        if (opts[pilih].idx < 0) return 0;
        return jalankan(opts[pilih].idx, depth + 1);
    }
}

static int bukaSubKejadian(const AksiCerita *src, int depth) {
    int i, w[MAXAKSI], tot = 0, r, pick = -1;
    for (i = 0; i < nall; i++) {
        w[i] = 0;
        if (ALL[i]->induk == INDUK_SUB && muncul(i, 0)) { w[i] = ALL[i]->bg == src->bg ? 3 : 1; tot += w[i]; }
    }
    if (!tot) return 0;
    r = acak(1, tot);
    for (i = 0; i < nall; i++) if (w[i] && (r -= w[i]) <= 0) { pick = i; break; }
    if (pick < 0) return 0;
    baris("%s", ALL[pick]->lanjut);
    loopNode(pick, NULL, depth + 1);
    return 1;
}

/* Menjalankan satu aksi terpilih. Mengembalikan 1 bila aksi (beserta rantainya) selesai. */
static int jalankan(int idx, int depth) {
    const AksiCerita *a;
    if (idx < 0 || idx >= nall) return 1;
    a = ALL[idx];
    kena[idx] = 1;
    pakaiEnergi(P, a->energi);
    if (a->sekali) dipakai[idx] = 1;
    if (a->energi == 0 && a->mode != M_CERITA) hariPakai[idx] = dayId;
    sambung(" %s", a->label);
    aksiSelesai++;

    if (a->mode == M_CERITA) {
        if (a->lanjut && *a->lanjut) sambung(" %s", a->lanjut);
        if (a->beriFlag >= 0 && !punyaFlag(P, a->beriFlag)) { setFlag(P, a->beriFlag); flagBaru(a->beriFlag); }
        if (punyaAnak[idx] && adaAnak(a->id, 0)) return loopNode(idx, "Aku akan...", depth);
        return 1;
    }
    selesaikan(a);
    if (a->enc && peluang(a->enc)) {                         /* pertarungan memakai combat Kisah (animasi, audio, boss utuh) */
        scrFlush();
        mulaiEncounter(P);
        return 1;
    }
    if (a->sub && peluang(a->sub) && bukaSubKejadian(a, depth)) return 1;
    if (punyaAnak[idx] && adaAnak(a->id, 0)) return loopNode(idx, "Selanjutnya aku akan...", depth);
    return 1;
}

/* ---------- API publik ---------- */
static int rollCuaca(void) {
    int i, tot = 0, r;
    for (i = 0; i < JUMLAH_CUACA; i++) tot += CUACA_BOBOT[i];
    r = acak(1, tot);
    for (i = 0; i < JUMLAH_CUACA; i++) if ((r -= CUACA_BOBOT[i]) <= 0) return i;
    return CUACA_CERAH;
}

void storyMulai(Player *p) {
    int i, j;
    P = p;
    nall = aksiTotal(); if (nall > MAXAKSI) nall = MAXAKSI;
    for (i = 0; i < nall; i++) ALL[i] = aksiKe(i);
    memset(punyaAnak, 0, sizeof punyaAnak); memset(dipakai, 0, sizeof dipakai);
    for (i = 0; i < nall; i++) {
        hariPakai[i] = -1;
        for (j = 0; j < nall; j++) if (ALL[j]->induk == ALL[i]->id) { punyaAnak[i] = 1; break; }
    }
    dayId = 0; cuaca = CUACA_CERAH; hariKe = 1; jenisHari = 1; aksiSelesai = 0; scr[0] = 0; note[0] = 0;
    jurnalReset(&jr);
    gfx_journal_sync(NULL, 0);
    para("Aku membuka mata di tepi hutan yang diselimuti kabut pekat. Tanpa ingatan, tanpa nama, tanpa harta. Obor-obor desa terdekat berkedip lemah di kejauhan.");
    scr[0] = 0;
}

void storySelesai(void) { jurnalBebas(&jr); }

void storyHariBaru(Player *p, int hariAksi, int hari) {
    P = p; dayId++; cuaca = rollCuaca(); hariKe = hari; jenisHari = hariAksi;
    refreshFlags(); hubPertama = 1;
    para("Umur %d, %s ke-%d. Cuaca %s.", p->umur, hariAksi ? "Hari Aksi" : "Hari Acak", hari, CUACA_TXT[cuaca]);
    scr[0] = 0;
}

void storyLaporHari(const Player *p) { (void)p; printf("\nCuaca hari ini: %s.\n", CUACA_TXT[batasi(cuaca, 0, JUMLAH_CUACA - 1)]); }

int storyHubTersedia(const Player *p) {
    int i;
    P = (Player *)p;
    for (i = 0; i < nall; i++) if (ALL[i]->induk == INDUK_PAGI && muncul(i, 0)) return 1;
    return 0;
}

int storyHub(Player *p) {
    int idx[MAXAKSI], w[MAXAKSI], n = 0, i, tot, r, k, pilih, tampil = 0;
    int dom, kedua;
    P = p; refreshFlags();
    dom = jalurDominan(p->jalur);
    kedua = dom == JALUR_NONE ? JALUR_NONE : jalurKedua(p->jalur, dom);
    for (i = 0; i < nall; i++)
        if (ALL[i]->induk == INDUK_PAGI && muncul(i, 0)) { idx[n] = i; w[n] = bobotHub(ALL[i], dom, kedua); n++; }
    nopt = 0;
    while (n > 0 && tampil < KARTU_HUB) {                 /* urutan acak berbobot: afinitas jalur maju ke depan */
        for (tot = 0, i = 0; i < n; i++) tot += w[i];
        r = acak(1, tot);
        for (k = 0; k < n - 1; k++) { if ((r -= w[k]) <= 0) break; }
        tambahOpsi(idx[k], ALL[idx[k]]->label);
        for (i = k; i < n - 1; i++) { idx[i] = idx[i + 1]; w[i] = w[i + 1]; }
        n--; tampil++;
    }
    if (!nopt) { printf("Hari ini tak ada cerita yang bisa kuikuti.\n"); return 0; }
    tambahOpsi(-1, "kembali ke jalan semula.");
    if (hubPertama) { para("Aku sudah berumur %d. Cuaca %s. Pagi ini aku akan...", p->umur, CUACA_TXT[cuaca]); hubPertama = 0; }
    else para("Tenagaku masih tersisa. Selanjutnya aku akan...");
    scr[0] = 0;
    pilih = tampilOpsi("");
    if (opts[pilih].idx < 0) return 0;
    scr[0] = 0;
    jalankan(opts[pilih].idx, 0);
    scrFlush();
    refreshFlags();
    return 1;
}

int storyHariAcak(Player *p) {
    int i, w[MAXAKSI], tot = 0, r, pick = -1;
    P = p;
    for (i = 0; i < nall; i++) {
        w[i] = 0;
        if (ALL[i]->induk == INDUK_ACAK && muncul(i, 0)) { w[i] = ALL[i]->perluFlag >= 0 ? 3 : 1; tot += w[i]; }
    }
    if (!tot) return 0;
    r = acak(1, tot);
    for (i = 0; i < nall; i++) if (w[i] && (r -= w[i]) <= 0) { pick = i; break; }
    if (pick < 0) return 0;
    para("Umur %d, Hari Acak ke-%d. Cuaca %s. %s", p->umur, hariKe, CUACA_TXT[batasi(cuaca, 0, JUMLAH_CUACA - 1)], ALL[pick]->lanjut);
    loopNode(pick, NULL, 0);
    scrFlush();
    refreshFlags();
    return 1;
}

void storyBossKalah(Player *p, int tingkat) {
    static const char *NAMA_BOS[4] = { "Alfa Serigala", "Kepala Bandit", "Naga Perbatasan", "Duskit the Fallen Knight" };
    int f = tingkat >= 0 && tingkat < 3 ? FLG_BOS1 + tingkat : FLG_BOS4;
    if (tingkat < 0 || tingkat > 3) return;
    setFlag(p, f);
    storyCatat("Aku mengalahkan %s.", NAMA_BOS[tingkat]);
}

void storyEnding(const Player *p, int ending) {
    int j;
    jurnalModePenting(&jr, 1);                       /* ending selalu tertulis, walau jurnal hampir penuh */
    jurnalTulis(&jr, "========== TAMAT ==========\n%s", namaEnding((Ending)ending));
    jurnalSambung(&jr, "\n\nUmur %d. Kesehatan %d, Mental %d, emas %d, Reputasi %d.",
                  p->umur, p->stat[STAT_KESEHATAN], p->stat[STAT_MENTAL], p->stat[STAT_KEKAYAAN], p->stat[STAT_REPUTASI]);
    jurnalSambung(&jr, "\nJalur hidupku:");
    for (j = 0; j < JUMLAH_JALUR; j++)
        jurnalSambung(&jr, " %s %d (tingkat %d)%s", JALUR_SINGKAT[j], jalurPoin(p, j), jalurTier(p, j), j + 1 < JUMLAH_JALUR ? "," : ".");
    jurnalModePenting(&jr, 0);
    gfx_journal_sync(jr.teks, jr.panjang);
}

int storyCakupan(unsigned char *ada, int kapasitas) {      /* salin bitmap cakupan; kembalikan total aksi */
    int i;
    for (i = 0; i < nall && i < kapasitas; i++) ada[i] = kena[i];
    return nall;
}
void storyCakupanReset(void) { memset(kena, 0, sizeof kena); }
const AksiCerita *storyAksiKe(int i) { return i >= 0 && i < nall ? ALL[i] : NULL; }
