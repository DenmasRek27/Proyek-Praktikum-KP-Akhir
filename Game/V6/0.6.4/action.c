#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include "action.h"
#include "aksi.h"
#include "combat.h"
#include "ending.h"
#include "outcome.h"
#include "shop.h"
#include "util.h"
#include "chronicle.h"

#define MAXAKSI 512
#define MAXMENU 16
#define KARTU_HAL 6           /* kartu aksi per halaman hub */
#define BONUS_RISIKO (-15)    /* aksi berisiko: peluang untung turun ke ~50% */
enum { R_SELESAI, R_KEMBALI };

static const Aksi *ALL[MAXAKSI];
static unsigned char punyaAnak[MAXAKSI], dipakai[MAXAKSI], batasUmur[MAXAKSI];   /* batasUmur: 0 = tanpa batas */
static int hariPakai[MAXAKSI];
static int nall, dayId;
static Player *P;
static char note[200];
static char infoTab[MAXMENU + 1][320];
static const char *LBL[JUMLAH_STAT] = { "Kes", "Men", "Emas", "Rep" };

static int menuAnak(int idx, int bolehKembali);

void aksiMulai(void) {
    int i, k;
    memset(dipakai, 0, sizeof dipakai);
    memset(hariPakai, 0, sizeof hariPakai);
    memset(punyaAnak, 0, sizeof punyaAnak);
    nall = aksiTotal() < MAXAKSI ? aksiTotal() : MAXAKSI;
    for (i = 0; i < nall; i++) { ALL[i] = aksiKe(i); batasUmur[i] = (unsigned char)aksiBatasUmur(ALL[i]->id); }
    for (i = 0; i < nall; i++)
        for (k = 0; k < nall; k++) if (ALL[k]->induk == ALL[i]->id) { punyaAnak[i] = 1; break; }
    dayId = 0;
}
void aksiHariBaru(void) { dayId++; }

/* ---------- Syarat kemunculan ---------- */
static int syarat(int idx) {
    const Aksi *a = ALL[idx];
    if (P->umur < a->minAge) return 0;
    if (batasUmur[idx] && P->umur > batasUmur[idx]) return 0;   /* sudah lewat masanya */
    if (a->perluFlag >= 0 && !punyaFlag(P, a->perluFlag)) return 0;
    if (a->tolakFlag >= 0 && punyaFlag(P, a->tolakFlag)) return 0;
    if (a->sekali && dipakai[idx]) return 0;
    if (P->cuaca < a->cuacaMin || P->cuaca > a->cuacaMaks) return 0;
    if (a->energi == 0 && a->mode != M_CERITA && hariPakai[idx] == dayId) return 0;
    return 1;
}
static int adaAnak(int id, int depth);
static int muncul(int idx, int depth) {
    const Aksi *a = ALL[idx];
    if (!syarat(idx) || P->energi < a->energi) return 0;
    if (punyaAnak[idx] && depth < 4 && !adaAnak(a->id, depth + 1)) return 0;
    return 1;
}
static int adaAnak(int id, int depth) {
    int i;
    for (i = 0; i < nall; i++) if (ALL[i]->induk == id && muncul(i, depth)) return 1;
    return 0;
}

/* ---------- Catatan efek ---------- */
static void noteAdd(const char *fmt, ...) {
    char b[64];
    size_t n = strlen(note);
    va_list ap;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    snprintf(note + n, sizeof note - n, "%s%s", n ? ", " : "", b);
}
static void chg(int st, int d) {
    if (st < 0 || st >= JUMLAH_STAT || !d) return;
    if (st == STAT_REPUTASI && d > 0) {              /* keramahan warga: cuaca buruk = orang-orang jengkel */
        d += moodWarga(P);
        if (d < 1) d = 1;
    }
    ubahStat(P, st, d);
    noteAdd("%s %+d", LBL[st], d);
}

static int ramuanAcak(int langka) {
    int r = acak(1, 100);
    if (langka > 0) r += langka;                 /* geser ke ramuan kekuatan/keberuntungan */
    if (r <= 40) return RAMUAN_HEAL;
    if (r <= 60) return RAMUAN_SEGAR;
    if (r <= 80) return RAMUAN_TENANG;
    return r <= 90 ? RAMUAN_DMG : RAMUAN_KARMA;
}

static void jarahan(const Aksi *a) {
    int n, i;
    switch (a->loot) {
    case L_RAMUAN: case L_RAMUAN_BAHAN:
        n = a->loot == L_RAMUAN_BAHAN ? acak(1, 2) : 1;
        i = ramuanAcak(0);
        n = tambahRamuan(P, i, n);
        if (n > 0) noteAdd("%s +%d", NAMA_RAMUAN[i], n); else noteAdd("tas ramuan penuh");
        if (a->loot == L_RAMUAN_BAHAN && acak(0, 1)) { i = acak(0, JUMLAH_EQ - 1); P->bahan[i]++; noteAdd("%s +1", NAMA_BAHAN[i]); }
        break;
    case L_BAHAN:
        i = acak(0, JUMLAH_EQ - 1); n = acak(1, 2); P->bahan[i] += n; noteAdd("%s +%d", NAMA_BAHAN[i], n); break;
    case L_EMAS:
        n = acak(3, 8); ubahStat(P, STAT_KEKAYAAN, n); noteAdd("emas +%d", n); break;
    default: break;
    }
}

static void flagBaru(int flag) {
    int j;
    if (flag < FLG_PEDANG1 || flag > FLG_TAMBANG3) return;
    j = (flag - FLG_PEDANG1) / 3;
    printf("* %s naik ke tingkat %d.\n", NAMA_JALUR[j], tierJalur(P, j));
}

/* Hasil aksi non-cerita. Return 1 bila sukses (selalu 1 selain M_RISIKO). */
static int selesaikan(const Aksi *a) {
    int bonus = (a->mode == M_RISIKO ? BONUS_RISIKO : 0) + bonusUmum(P), i;
    Outcome o = a->mode == M_PASTI ? OUT_UNTUNG : tentukanOutcome(karmaTotal(P), bonus);
    int sukses = a->mode == M_RISIKO ? outcomeBagus(o) : 1;
    for (i = 0; i < 2; i++) {
        if (!sukses) chg(a->bad[i].stat, a->bad[i].lo);
        else chg(a->e[i].stat, a->e[i].lo + (a->e[i].hi - a->e[i].lo) * (4 - (int)o) / 4);
    }
    /* Energi >= 2 tanpa jaminan: Sangat Rugi menggigit sedikit. Energi 1 selalu aman. */
    if (a->mode == M_NORMAL && a->energi >= 2 && o == OUT_SANGAT_RUGI) chg(STAT_KESEHATAN, -3);
    if (a->karma) { ubahKarma(P, a->karma); noteAdd("Karma %+d", a->karma); }
    if (a->jalur >= 0 && a->bobot) { tambahJalur(P, a->jalur, a->bobot); noteAdd("%s +%d", JALUR_SINGKAT[a->jalur], a->bobot); }
    if (a->loot && outcomeBagus(o)) jarahan(a);
    if (a->lanjut && *a->lanjut) { printf("%s\n", a->lanjut); catatSambung(" %s", a->lanjut); }
    if (a->mode == M_RISIKO && !sukses) { printf("Kali ini nasib tidak berpihak padaku.\n"); catatSambung(" Kali ini nasib tidak berpihak padaku."); }
    if (*note) {
        if (a->mode == M_PASTI) printf("[%s]\n", note);
        else printf("[%s: %s]\n", namaOutcome(o), note);
        catatSambung(" [%s]", note);
    }
    if (sukses && a->beriFlag >= 0 && !punyaFlag(P, a->beriFlag)) { setFlag(P, a->beriFlag); flagBaru(a->beriFlag); }
    return sukses;
}

/* ---------- Menu + pratinjau pohon (A/D di GUI, ?N di konsol) ---------- */
static void app(char *o, size_t n, const char *fmt, ...) {
    size_t l = strlen(o);
    va_list ap;
    if (l >= n - 1) return;
    va_start(ap, fmt); vsnprintf(o + l, n - l, fmt, ap); va_end(ap);
}

static void infoAksi(const Aksi *a, char *o, size_t n) {
    int i, c = 0, k;
    const char *rs;
    o[0] = 0;
    if (a->mode == M_CERITA && a->energi == 0) app(o, n, "Gratis - membuka cabang");
    else {
        rs = a->energi == 0 ? "Gratis (sekali sehari)" : a->mode == M_PASTI ? "Pasti" : a->mode == M_RISIKO ? "Berisiko"
             : a->energi >= 2 ? "Sedang" : "Aman";
        app(o, n, "Energi %d - %s", a->energi, rs);
    }
    for (i = 0; i < 2; i++)
        if (a->e[i].stat >= 0) { app(o, n, "%s%s %+d..%+d", c ? ", " : " | Efek: ", LBL[a->e[i].stat], a->e[i].lo, a->e[i].hi); c++; }
    if (a->mode == M_RISIKO) {
        c = 0;
        for (i = 0; i < 2; i++)
            if (a->bad[i].stat >= 0) { app(o, n, "%s%s %+d", c ? ", " : " | Jika gagal: ", LBL[a->bad[i].stat], a->bad[i].lo); c++; }
    }
    if (a->jalur >= 0 && a->bobot) app(o, n, " | Jalur %s +%d", JALUR_SINGKAT[a->jalur], a->bobot);
    if (a->enc) app(o, n, " | Peluang pertarungan %d%%", a->enc);
    if (a->loot) app(o, n, " | Bisa menjatuhkan jarahan");
    c = 0;
    for (k = 0; k < nall && c < 5; k++)
        if (ALL[k]->induk == a->id) {
            if (!c) app(o, n, " | Cabang lanjutan:");
            if (syarat(k)) app(o, n, " | > %.34s (E%d)", ALL[k]->label, ALL[k]->energi);
            else app(o, n, " | > ??? (terkunci)");
            c++;
        }
}

static const char *infoCb(int n) { return (n >= 1 && n <= MAXMENU) ? infoTab[n] : ""; }
static int pilihMenu(int n) { return bacaPilihanInfo(1, n, infoCb); }

static void printOpsi(int n, const char *label, const char *info) {
    char b[200];
    snprintf(b, sizeof b, "%s", label);
    b[0] = (char)toupper((unsigned char)b[0]);
    printf("%d. %s\n", n, b);
    snprintf(infoTab[n], sizeof infoTab[n], "%s", info ? info : "");
    gfx_opt_info(n, infoTab[n]);
}
static void printOpsiAksi(int n, const Aksi *a) {
    char inf[320];
    infoAksi(a, inf, sizeof inf);
    printOpsi(n, a->label, inf);
}

/* ---------- Menjalankan aksi ---------- */
static int bukaSub(const Aksi *src) {
    int i, w[MAXAKSI], tot = 0, r, pick = -1;
    for (i = 0; i < nall; i++) {
        w[i] = 0;
        if (ALL[i]->induk == INDUK_SUB && muncul(i, 0)) { w[i] = ALL[i]->bg == src->bg ? 3 : 1; tot += w[i]; }
    }
    if (!tot) return 0;
    r = acak(1, tot);
    for (i = 0; i < nall; i++) if (w[i] && (r -= w[i]) <= 0) { pick = i; break; }
    printf("\n%s\nAku akan...\n", ALL[pick]->lanjut);
    catat("%s", ALL[pick]->lanjut);
    menuAnak(pick, 0);
    return 1;
}

static int pilihAksi(int idx) {
    const Aksi *a = ALL[idx];
    int sukses, enc, kembali = (a->induk == INDUK_PAGI || a->induk >= 0);
    pakaiEnergi(P, a->energi);
    if (a->sekali) dipakai[idx] = 1;
    if (a->energi == 0 && a->mode != M_CERITA) hariPakai[idx] = dayId;
    note[0] = 0;
    printf("\nAku %s\n", a->label);
    catat("Aku %s", a->label);
    if (a->mode == M_CERITA) {
        if (a->lanjut && *a->lanjut) { printf("%s\n", a->lanjut); catatSambung(" %s", a->lanjut); }
        if (a->beriFlag >= 0 && !punyaFlag(P, a->beriFlag)) { setFlag(P, a->beriFlag); flagBaru(a->beriFlag); }
        if (punyaAnak[idx]) { printf("Aku akan...\n"); return menuAnak(idx, kembali); }
        return R_SELESAI;
    }
    sukses = selesaikan(a);
    segarkanFlag(P);
    if (cekGagal(P) != ENDING_NONE) return R_SELESAI;
    enc = a->enc;
    if (a->mode == M_RISIKO && !sukses) enc += 15 * a->energi;     /* gagal berisiko memancing masalah */
    enc = enc * pctBuruk(P) / 100;                                 /* cuaca buruk memancing bahaya, cuaca cerah menjauhkannya */
    if (enc && peluang(enc)) { mulaiEncounterDi(P, a->bg); return R_SELESAI; }
    if (a->sub && peluang(a->sub) && bukaSub(a)) return R_SELESAI;
    if (punyaAnak[idx] && adaAnak(a->id, 0)) { printf("Selanjutnya aku akan...\n"); return menuAnak(idx, kembali); }
    return R_SELESAI;
}

static int menuAnak(int idx, int kembali) {
    int pid = ALL[idx]->id;
    for (;;) {
        int ids[MAXMENU], n = 0, i, c, r;
        for (i = 0; i < nall && n < MAXMENU - 2; i++)
            if (ALL[i]->induk == pid && muncul(i, 0)) { ids[n++] = i; printOpsiAksi(n, ALL[i]); }
        if (!n && !kembali) { printf("Tidak ada lagi yang bisa kulakukan di sini.\n"); return R_SELESAI; }
        if (kembali) printOpsi(n + 1, "kembali ke jalan semula.", "Kembali ke pilihan sebelumnya.");
        c = pilihMenu(n + (kembali ? 1 : 0));
        if (kembali && c == n + 1) { printf("Aku kembali ke jalan semula.\n"); return R_KEMBALI; }
        r = pilihAksi(ids[c - 1]);
        if (r == R_KEMBALI) continue;
        return R_SELESAI;
    }
}

/* ---------- Hub Hari Aksi ---------- */
static int bobotHub(const Aksi *a, int dom, int kedua) {
    int w = 4;
    if (a->jalur >= 0) {
        w += jalurPoin(P, a->jalur) / 3;
        if (a->jalur == dom) w += 4; else if (a->jalur == kedua) w += 2;
    } else w -= (P->umur - a->minAge) / 10;
    return w < 1 ? 1 : w;
}

/* Meracik herbal: 1 energi, hasil ramuan acak. Akar dan karma baik menaikkan peluang ramuan langka. */
static void racikHerbal(Player *p) {
    Outcome o;
    int n, i;
    if (!pakaiEnergi(p, 1)) { printf("Tenagaku tidak cukup untuk meracik.\n"); return; }
    printf("\nAku meracik herbal dari persediaan yang ada...\n");
    catat("Aku meracik herbal dari persediaan yang ada.");
    o = tentukanOutcome(karmaTotal(p), bonusUmum(p) + 5 * tierJalur(p, JALUR_AKAR));
    if (o >= OUT_RUGI) { printf("Ramuanku gosong dan tak bisa dipakai.\n"); return; }
    n = o == OUT_SANGAT_UNTUNG ? 2 : 1;
    i = ramuanAcak(4 * tierJalur(p, JALUR_AKAR) + (p->karma > KARMA_BAIK ? 6 : 0));
    n = tambahRamuan(p, i, n);
    tambahJalur(p, JALUR_AKAR, 1);
    if (n > 0) printf("[%s: %s +%d, Akar +1]\n", namaOutcome(o), NAMA_RAMUAN[i], n);
    else printf("[%s: tas ramuanku penuh, hasil racikan terbuang, Akar +1]\n", namaOutcome(o));
}

enum { PK_AKSI, PK_LAIN, PK_TOKO, PK_TEMPA, PK_TAMBANG, PK_TAS, PK_RACIK, PK_AKHIR };

#ifndef BIAYA_REFRESH
#define BIAYA_REFRESH 2        /* energi yang dipakai untuk "melihat pilihan aksi lainnya" */
#endif

/* Susun urutan kartu hub: acak berbobot, afinitas jalur (dominan/kedua + poin) maju ke depan. */
static int susunHub(Player *p, int *ord) {
    int idx[MAXAKSI], w[MAXAKSI], n = 0, no = 0, i, k, tot, r, dom, kedua;
    dom = jalurDominan(p->jalur);
    kedua = dom == JALUR_NONE ? JALUR_NONE : jalurKedua(p->jalur, dom);
    for (i = 0; i < nall; i++)
        if (ALL[i]->induk == INDUK_PAGI && muncul(i, 0)) { idx[n] = i; w[n] = bobotHub(ALL[i], dom, kedua); n++; }
    while (n > 0) {
        for (tot = 0, i = 0; i < n; i++) tot += w[i];
        r = acak(1, tot);
        for (k = 0; k < n - 1; k++) if ((r -= w[k]) <= 0) break;
        ord[no++] = idx[k];
        for (i = k; i < n - 1; i++) { idx[i] = idx[i + 1]; w[i] = w[i + 1]; }
        n--;
    }
    return no;
}

/* Kartu yang baru saja dilihat dipindah ke belakang (urutan relatif tetap), supaya refresh memunculkan yang baru lebih dulu. */
static void geserKeBelakang(int *ord, int no, const int *lihat, int nl) {
    int tmp[MAXAKSI], n = 0, i, j, ada;
    for (i = 0; i < no; i++) {
        for (ada = 0, j = 0; j < nl; j++) if (lihat[j] == ord[i]) { ada = 1; break; }
        if (!ada) tmp[n++] = ord[i];
    }
    for (i = 0; i < no; i++) {
        for (ada = 0, j = 0; j < nl; j++) if (lihat[j] == ord[i]) { ada = 1; break; }
        if (ada) tmp[n++] = ord[i];
    }
    for (i = 0; i < no; i++) ord[i] = tmp[i];
}

int jalankanAksiKerja(Player *p) {
    int ord[MAXAKSI], no, i;
    P = p;
    no = susunHub(p, ord);
    for (;;) {
        int pk[MAXMENU], pa[MAXMENU], m = 0, c, shown = no < KARTU_HAL ? no : KARTU_HAL;
        printf("\nTenagaku tersisa %d. Aku akan...\n", p->energi);
        for (i = 0; i < shown; i++) { pk[m] = PK_AKSI; pa[m] = ord[i]; printOpsiAksi(m + 1, ALL[ord[i]]); m++; }
        if (no > KARTU_HAL && p->energi >= BIAYA_REFRESH) {
            pk[m] = PK_LAIN;
            printOpsi(m + 1, "melihat pilihan aksi lainnya.", "Energi 2 - Mengganti daftar dengan aksi lain yang tersedia hari ini. Tenaga terpakai walau tak ada aksi yang dijalankan.");
            m++;
        }
        pk[m] = PK_TOKO;  printOpsi(m + 1, "mampir ke toko.", "Beli/jual ramuan, bahan, dan membership. Tidak memakai energi."); m++;
        pk[m] = PK_TEMPA; printOpsi(m + 1, "mampir ke bengkel pandai besi.", "Rakit dan tingkatkan perlengkapan. Tidak memakai energi."); m++;
        if (p->umur >= UMUR_TAMBANG_MIN && p->umur <= UMUR_TAMBANG_MAKS) {
            pk[m] = PK_TAMBANG;
            printOpsi(m + 1, "pergi ke tambang.", "Cari ore untuk merakit dan meningkatkan perlengkapan, atau dijual di toko. Tiap aksi menggali memakan energi dan menguras Mental 10; musuh bisa muncul di kedalaman.");
            m++;
        }
        pk[m] = PK_TAS;   printOpsi(m + 1, "membuka tas dan meneguk ramuan.", "Pakai ramuan. Tidak memakai energi."); m++;
        if (p->umur >= 6 && p->energi >= 1) {
            pk[m] = PK_RACIK; printOpsi(m + 1, "meracik herbal sederhana.", "Energi 1 | Hasil: 1 ramuan acak (Akar menambah peluang ramuan langka) | Jalur Akar +1"); m++;
        }
        pk[m] = PK_AKHIR; printOpsi(m + 1, "mengakhiri hari ini.", "Lanjut ke hari berikutnya."); m++;
        c = pilihMenu(m) - 1;
        switch (pk[c]) {
        case PK_LAIN: {
            int lihat[KARTU_HAL];
            for (i = 0; i < shown; i++) lihat[i] = ord[i];
            pakaiEnergi(p, BIAYA_REFRESH);
            printf("\nAku menghabiskan tenaga untuk mencari kesempatan lain. Tenaga -%d.\n", BIAYA_REFRESH);
            catat("Aku menghabiskan tenaga untuk mencari kesempatan lain.");
            if (p->energi <= 0) return 0;          /* tenaga habis: hari berakhir tanpa aksi */
            no = susunHub(p, ord);                 /* daftar disusun ulang (energi berubah, aksi lain bisa gugur) */
            geserKeBelakang(ord, no, lihat, shown);
            continue;
        }
        case PK_AKSI:  pilihAksi(pa[c]); segarkanFlag(p); return 0;
        case PK_TOKO:  gfx_push(GFX_SC_SHOP); bukaToko(p); gfx_pop(); return 0;
        case PK_TEMPA: gfx_push(GFX_SC_SMITH); bukaPandaiBesi(p); gfx_pop(); return 0;
        case PK_TAMBANG: bukaTambang(p); segarkanFlag(p); return 0;
        case PK_TAS:   pakaiRamuan(p, 0); return 0;
        case PK_RACIK: racikHerbal(p); return 0;
        default:       printf("Aku mengakhiri hari ini.\n"); return 1;
        }
    }
}

/* ---------- Hari Acak ---------- */
void jalankanHariAcak(Player *p) {
    int i, w[MAXAKSI], tot = 0, r, pick = -1;
    P = p;
    for (i = 0; i < nall; i++) {
        w[i] = 0;
        if (ALL[i]->induk == INDUK_ACAK && muncul(i, 0)) {
            int f = ALL[i]->perluFlag;
            w[i] = f >= 0 ? 3 : 1;
            if (ALL[i]->jalur >= 0) {                          /* cerita yang sudah kutempuh makin sering datang */
                w[i] += jalurPoin(p, ALL[i]->jalur) / 3;
                if (ALL[i]->jalur == jalurDominan(p->jalur)) w[i] += 2;
            }
            if (f == FLG_BAIK || f == FLG_BERKAH) w[i] = w[i] * pctBaik(p) / 100;
            else if (f == FLG_BURUK || f == FLG_KEJAM) w[i] = w[i] * pctBuruk(p) / 100;
            if (w[i] < 1) w[i] = 1;
            tot += w[i];
        }
    }
    if (!tot) { printf("Hari ini berlalu tenang.\n"); return; }
    r = acak(1, tot);
    for (i = 0; i < nall; i++) if (w[i] && (r -= w[i]) <= 0) { pick = i; break; }
    printf("Cuaca %s. %s\nAku akan...\n", NAMA_CUACA[p->cuaca], ALL[pick]->lanjut);
    catatSambung(" %s", ALL[pick]->lanjut);
    menuAnak(pick, 0);
    segarkanFlag(p);
}
