#include <stdio.h>
#include <string.h>
#include "aksi.h"
#include "player.h"
#include "validasi.h"

/* Flag yang diberikan / dibaca langsung oleh KODE mesin (bukan tabel). Dipelihara manual
 * dan dicek tes: flag baru yang tak terdaftar di sini dan tak dipakai tabel akan dilaporkan. */
static const int FLAG_DIBERI_KODE[] = { FLG_LUKA_BERAT, FLG_TENAR, FLG_BOS1, FLG_BOS2, FLG_BOS3 };
static const int FLAG_DIBACA_KODE[] = {
    FLG_PEDANG1, FLG_PEDANG2, FLG_PEDANG3, FLG_AKAR1, FLG_AKAR2, FLG_AKAR3,
    FLG_KERTAS1, FLG_KERTAS2, FLG_KERTAS3, FLG_KANTONG1, FLG_KANTONG2, FLG_KANTONG3,
    FLG_LANGKAH1, FLG_LANGKAH2, FLG_LANGKAH3, FLG_LENTERA1, FLG_LENTERA2, FLG_LENTERA3,
    FLG_KAWAN_DESA, FLG_KAWAN_HUTAN, FLG_KAWAN_PASAR
};
#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))

static int dalam(const int *a, int n, int v) { int i; for (i = 0; i < n; i++) if (a[i] == v) return 1; return 0; }

typedef struct { char *p; int kap, n; } Lap;
static void tulis(Lap *l, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
#include <stdarg.h>
static void tulis(Lap *l, const char *fmt, ...) {
    va_list ap;
    int w;
    if (!l->p || l->kap <= 0 || l->n >= l->kap - 1) return;
    va_start(ap, fmt);
    w = vsnprintf(l->p + l->n, (size_t)(l->kap - l->n), fmt, ap);
    va_end(ap);
    if (w > 0) l->n += (w < l->kap - l->n) ? w : (l->kap - l->n - 1);
}

static const AksiCerita *cariId(const AksiCerita **t, int n, int id) {
    int i;
    for (i = 0; i < n; i++) if (t[i]->id == id) return t[i];
    return NULL;
}

int validasiPohon(char *lap, int kap, int *peringatan) {
    const AksiCerita *tab[MAXAKSI * 2];
    int n = aksiTotal(), i, k, galat = 0, warn = 0, langkah;
    Lap L; L.p = lap; L.kap = kap; L.n = 0;
    if (lap && kap > 0) lap[0] = 0;
    if (n > MAXAKSI) { tulis(&L, "GALAT: %d aksi melebihi MAXAKSI=%d (sisanya tak termuat).\n", n, MAXAKSI); galat++; n = MAXAKSI; }
    for (i = 0; i < n; i++) tab[i] = aksiKe(i);

    for (i = 0; i < n; i++) {
        const AksiCerita *a = tab[i];
        int e;
        if (!a) { tulis(&L, "GALAT: baris %d NULL.\n", i); galat++; continue; }
        /* id unik */
        for (k = i + 1; k < n; k++)
            if (tab[k] && tab[k]->id == a->id) { tulis(&L, "GALAT: id %d ganda.\n", a->id); galat++; }
        /* induk valid */
        if (a->induk == a->id) { tulis(&L, "GALAT: id %d menjadi induk dirinya sendiri.\n", a->id); galat++; }
        else if (a->induk >= 0 && !cariId(tab, n, a->induk)) { tulis(&L, "GALAT: id %d punya induk %d yang tak ada (yatim).\n", a->id, a->induk); galat++; }
        else if (a->induk < 0 && a->induk != INDUK_PAGI && a->induk != INDUK_ACAK && a->induk != INDUK_SUB) {
            tulis(&L, "GALAT: id %d induk khusus %d tak dikenal.\n", a->id, a->induk); galat++;
        }
        /* rantai ke akar: tanpa siklus, kedalaman <= MAXSTK */
        { const AksiCerita *c = a; langkah = 1;
          while (c && c->induk >= 0 && langkah <= MAXSTK + 1) { c = cariId(tab, n, c->induk); langkah++; }
          if (langkah > MAXSTK) { tulis(&L, "GALAT: id %d terlalu dalam/berputar (rantai %d > MAXSTK %d).\n", a->id, langkah, MAXSTK); galat++; } }
        /* rentang field */
        if (a->jalur < JALUR_NONE || a->jalur >= JUMLAH_JALUR) { tulis(&L, "GALAT: id %d jalur %d.\n", a->id, a->jalur); galat++; }
        if (a->mode > M_CERITA) { tulis(&L, "GALAT: id %d mode %d.\n", a->id, a->mode); galat++; }
        if (a->vibe >= JUMLAH_VIBE) { tulis(&L, "GALAT: id %d vibe %d.\n", a->id, a->vibe); galat++; }
        if (a->bg >= JUMLAH_LATAR) { tulis(&L, "GALAT: id %d bg %d.\n", a->id, a->bg); galat++; }
        if (a->loot > L_EMAS) { tulis(&L, "GALAT: id %d loot %d.\n", a->id, a->loot); galat++; }
        if (a->cuacaMin > a->cuacaMaks || a->cuacaMaks >= JUMLAH_CUACA) { tulis(&L, "GALAT: id %d rentang cuaca %d..%d.\n", a->id, a->cuacaMin, a->cuacaMaks); galat++; }
        if (!a->label || !*a->label) { tulis(&L, "GALAT: id %d tanpa label.\n", a->id); galat++; }
        if (a->perluFlag >= FLG_JUMLAH || a->tolakFlag >= FLG_JUMLAH || a->beriFlag >= FLG_JUMLAH) { tulis(&L, "GALAT: id %d flag di luar enum.\n", a->id); galat++; }
        if (FLG_JUMLAH > JUMLAH_FLAG) { tulis(&L, "GALAT: FLG_JUMLAH %d > kapasitas bitfield %d.\n", FLG_JUMLAH, JUMLAH_FLAG); galat++; }
        for (e = 0; e < 2; e++) {
            if (a->e[e].stat < -1 || a->e[e].stat >= JUMLAH_STAT) { tulis(&L, "GALAT: id %d e[%d].stat %d.\n", a->id, e, a->e[e].stat); galat++; }
            if (a->bad[e].stat < -1 || a->bad[e].stat >= JUMLAH_STAT) { tulis(&L, "GALAT: id %d bad[%d].stat %d.\n", a->id, e, a->bad[e].stat); galat++; }
            if (a->e[e].stat >= 0 && a->e[e].lo > a->e[e].hi) { tulis(&L, "GALAT: id %d e[%d] lo>hi.\n", a->id, e); galat++; }
        }
        /* energi terjangkau */
        { int maks = (a->minAge <= UMUR_DEWASA ? ENERGI_AWAL : ENERGI_DEWASA + BONUS_MEMBERSHIP);
          if (a->energi > maks) { tulis(&L, "GALAT: id %d butuh energi %d > maksimum %d pada umur %d.\n", a->id, a->energi, maks, a->minAge); galat++; } }
        /* anak lebih awal dari induk = tak terjangkau */
        if (a->induk >= 0) {
            const AksiCerita *p = cariId(tab, n, a->induk);
            if (p && a->minAge < p->minAge) { tulis(&L, "PERINGATAN: id %d (umur %d) lebih awal dari induk %d (umur %d).\n", a->id, a->minAge, p->id, p->minAge); warn++; }
        }
    }

    /* Pembuka acak/sub dan simpul cerita wajib punya jalan keluar gratis (energi 0). */
    for (i = 0; i < n; i++) {
        const AksiCerita *a = tab[i];
        int ada = 0, gratis = 0;
        if (!a) continue;
        for (k = 0; k < n; k++)
            if (tab[k] && tab[k]->induk == a->id) { ada = 1; if (tab[k]->energi == 0) gratis = 1; }
        if ((a->induk == INDUK_ACAK || a->induk == INDUK_SUB) && !ada) { tulis(&L, "GALAT: pembuka %d tanpa anak (pemain akan terjebak di simpul kosong).\n", a->id); galat++; }
        else if ((a->induk == INDUK_ACAK || a->induk == INDUK_SUB) && !gratis) { tulis(&L, "GALAT: pembuka %d tanpa anak berenergi 0 (bisa buntu saat energi habis).\n", a->id); galat++; }
        else if (ada && !gratis && a->mode == M_CERITA) { tulis(&L, "PERINGATAN: simpul %d tanpa anak berenergi 0 (pemain tetap bisa 'kembali').\n", a->id); warn++; }
    }

    /* Flag yang disyaratkan tabel harus bisa diperoleh. */
    for (i = 0; i < n; i++) {
        int f;
        if (!tab[i]) continue;
        for (f = 0; f < 2; f++) {
            int need = f == 0 ? tab[i]->perluFlag : tab[i]->tolakFlag;
            int pernah = 0;
            if (need < 0) continue;
            if (dalam(FLAG_DIBERI_KODE, N(FLAG_DIBERI_KODE), need)) pernah = 1;
            for (k = 0; k < n && !pernah; k++) if (tab[k] && tab[k]->beriFlag == need) pernah = 1;
            if (!pernah && f == 0) { tulis(&L, "GALAT: id %d mensyaratkan flag %d yang tak pernah diberikan.\n", tab[i]->id, need); galat++; }
        }
    }
    if (peringatan) *peringatan = warn;
    tulis(&L, "Ringkasan pohon: %d aksi, %d galat, %d peringatan.\n", n, galat, warn);
    return galat;
}

static const char *NAMA_FLAG[FLG_JUMLAH] = {
    "HUTAN_MASUK", "HUTAN_DALAM", "PEDANG1", "PEDANG2", "PEDANG3", "AKAR1", "AKAR2", "AKAR3",
    "KERTAS1", "KERTAS2", "KERTAS3", "KANTONG1", "KANTONG2", "KANTONG3", "LANGKAH1", "LANGKAH2", "LANGKAH3",
    "LENTERA1", "LENTERA2", "LENTERA3", "BOS1", "BOS2", "BOS3", "KAWAN_DESA", "KAWAN_HUTAN", "KAWAN_PASAR",
    "LUKA_BERAT", "TENAR", "PENGEMBARA"
};

int validasiFlag(char *lap, int kap) {
    int n = aksiTotal(), f, i, yatim = 0;
    Lap L; L.p = lap; L.kap = kap; L.n = 0;
    if (lap && kap > 0) lap[0] = 0;
    tulis(&L, "%-12s %-8s %-8s %-8s %s\n", "flag", "diberi", "syarat", "kode-baca", "status");
    for (f = 0; f < FLG_JUMLAH; f++) {
        int diberi = dalam(FLAG_DIBERI_KODE, N(FLAG_DIBERI_KODE), f), syarat = 0, baca = dalam(FLAG_DIBACA_KODE, N(FLAG_DIBACA_KODE), f);
        const char *st;
        for (i = 0; i < n; i++) {
            const AksiCerita *a = aksiKe(i);
            if (!a) continue;
            if (a->beriFlag == f) diberi = 1;
            if (a->perluFlag == f || a->tolakFlag == f) syarat = 1;
        }
        if (diberi && (syarat || baca)) st = "AKTIF";
        else if (diberi) { st = "penanda progres (diberi, belum dibaca; untuk Quest V5.4)"; yatim++; }
        else if (syarat || baca) st = "DIBACA TAPI TAK PERNAH DIBERI";
        else { st = "TIDAK DIPAKAI"; yatim++; }
        if (f < FLG_JUMLAH) tulis(&L, "%-12s %-8s %-8s %-8s %s\n", NAMA_FLAG[f], diberi ? "ya" : "-", syarat ? "ya" : "-", baca ? "ya" : "-", st);
    }
    return yatim;
}
