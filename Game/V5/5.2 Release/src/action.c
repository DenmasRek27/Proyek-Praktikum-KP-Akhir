#include <stdio.h>
#include "action.h"
#include "combat.h"
#include "outcome.h"
#include "util.h"
#include "shop.h"
#include "story.h"

#define JUMLAH_AKSI 6

typedef struct {
    const char *nama;
    int minUmur;
    int biayaEnergi;
    int statUtama;
    int biayaKes;
    int biayaMental;
} Aksi;

static const Aksi DAFTAR_AKSI[JUMLAH_AKSI] = {
    { "Bermain & mengamati sekitar", 1,  1, STAT_MENTAL,    0, 0 },
    { "Mengambil kayu & ranting",    4,  1, STAT_KEKAYAAN,  1, 0 },
    { "Meramu herbal sederhana",     6,  1, STAT_KESEHATAN, 0, 1 },
    { "Bekerja di ladang",           8,  2, STAT_KEKAYAAN,  2, 0 },
    { "Bergaul di desa",             8,  1, STAT_REPUTASI,  0, 1 },
    { "Berburu di hutan",            12, 3, STAT_KEKAYAAN,  3, 1 }
};

static void subEventHewanTerperangkap(Player *p) {
    int pilih;
    Outcome o;

    printf("\n[Sub-Kejadian] Saat mengambil kayu, kamu menemukan seekor hewan kecil terperangkap jerat!\n");
    printf("Energi tersisa: %d/%d | Karma: %d\n", p->energi, p->energiMaks, p->karma);
    printf("1. Bantu lepaskan (butuh 1 energi -> Karma naik, peluang dapat loot)\n");
    printf("2. Abaikan dan lanjutkan kerja\n");
    pilih = bacaAngka(1, 2);

    if (pilih == 2) {
        printf("Kamu mengabaikan hewan itu dan melanjutkan pekerjaan.\n");
        return;
    }

    if (!pakaiEnergi(p, 1)) {
        printf("Energimu terlalu habis untuk membantu! Kamu terpaksa meninggalkannya.\n");
        return;
    }

    ubahKarma(p, 5);
    printf("Kamu berusaha melepaskan jeratnya. Karma meningkat (+5) untuk keberuntungan ke depan.\n");

    o = tentukanOutcome(karmaEfektif(p), 10);
    if (o <= OUT_UNTUNG) {
        p->ramuan[RAMUAN_HEAL]++;
        ubahStat(p, STAT_MENTAL, 4);
        printf("Hewan terbebas! Kamu menemukan 1 ramuan di dekat semak dan hati terasa lega.\n");
    } else if (o == OUT_NETRAL) {
        ubahStat(p, STAT_MENTAL, 3);
        printf("Hewan terbebas dan lari masuk hutan. Tidak ada loot tambahan, tapi hatimu tenang.\n");
    } else {
        ubahStat(p, STAT_KESEHATAN, -4);
        printf("Hewan itu panik dan menggigit tanganmu sebelum kabur! Kesehatan -4.\n");
    }
}

int jalankanAksiKerja(Player *p) {
    int i, pilih, jumlahTersedia = 0, indeksAsli;
    int indeksAksi[JUMLAH_AKSI];
    const Aksi *a;
    Outcome o;

    for (i = 0; i < JUMLAH_AKSI; i++) {
        if (p->umur >= DAFTAR_AKSI[i].minUmur) {
            indeksAksi[jumlahTersedia++] = i;
        }
    }

    while (1) {
        int ix = jumlahTersedia + 1, ixCerita = 0, ixToko, ixTempa, ixRamuan, ixAkhir;
#ifndef NO_V53
        if (p->energi >= 1 && storyHubTersedia(p)) ixCerita = ix++;   /* kartu cerita jalur hidup (registry V5.3) */
#endif
        ixToko = ix++; ixTempa = ix++; ixRamuan = ix++; ixAkhir = ix++;
        printf("\nPilih aktivitas (Energi tersedia: %d/%d):\n", p->energi, p->energiMaks);
        for (i = 0; i < jumlahTersedia; i++) {
            a = &DAFTAR_AKSI[indeksAksi[i]];
            printf("%d. %s [Energi -%d]\n", i + 1, a->nama, a->biayaEnergi);
        }
        if (ixCerita) printf("%d. Menjalani kisah hari ini (jalur hidup)\n", ixCerita);
        printf("%d. Toko\n%d. Pandai Besi\n%d. Pakai Ramuan\n%d. Akhiri hari\n", ixToko, ixTempa, ixRamuan, ixAkhir);

        pilih = bacaAngka(1, ixAkhir);
        if (ixCerita && pilih == ixCerita) { if (storyHub(p)) return 0; continue; }
        if (pilih == ixToko)   { gfx_push(GFX_SC_SHOP); bukaToko(p); gfx_pop(); continue; }
        if (pilih == ixTempa)  { gfx_push(GFX_SC_SMITH); bukaPandaiBesi(p); gfx_pop(); continue; }
        if (pilih == ixRamuan) { pakaiRamuan(p, 0); continue; }
        if (pilih == ixAkhir)  { printf("Kamu mengakhiri hari ini.\n"); return 1; }

        a = &DAFTAR_AKSI[indeksAksi[pilih - 1]];
        if (p->energi >= a->biayaEnergi) break;
        printf("Energi tidak cukup (butuh %d, sisa %d).\n", a->biayaEnergi, p->energi);
    }

    pakaiEnergi(p, a->biayaEnergi);
    ubahStat(p, STAT_KESEHATAN, -a->biayaKes);
    ubahStat(p, STAT_MENTAL, -a->biayaMental);

    o = tentukanOutcome(karmaEfektif(p), 0);
    ubahStat(p, a->statUtama, deltaOutcome(o));
    printf("%s -> %s (%s %+d | Energi sisa %d/%d)\n",
           a->nama, namaOutcome(o), NAMA_STAT[a->statUtama], deltaOutcome(o),
           p->energi, p->energiMaks);

    indeksAsli = indeksAksi[pilih - 1];
    if (indeksAsli == 1 && acak(1, 100) <= 45) {
        subEventHewanTerperangkap(p);
    }
    if (indeksAsli == 2 && o <= OUT_UNTUNG) {
        p->ramuan[RAMUAN_HEAL]++;
        printf("Kamu berhasil membuat 1 ramuan.\n");
    }
    if (o == OUT_SANGAT_RUGI && p->umur >= 8) {
        printf("Sesuatu mengganggumu di tengah pekerjaan!\n");
        mulaiEncounter(p);
    }
    return 0;
}

void jalankanWaktuLuang(Player *p) {
    Outcome o;
    int s;

#ifndef NO_V53
    /* Perilaku asli dipertahankan (50% bertemu seseorang); sisanya kini kejadian cerita dari registry. */
    if (p->umur >= 8 && acak(1, 100) <= 50) {
        printf("\nDi hari ini, kamu berpapasan dengan seseorang di perjalanan!\n");
        mulaiEncounter(p);
        return;
    }
    if (storyHariAcak(p)) return;
    printf("\nDi hari ini, kamu ");
#else
    printf("\nDi hari ini, kamu ");
    if (p->umur >= 8 && acak(1, 100) <= 50) {
        printf("berpapasan dengan seseorang di perjalanan!\n");
        mulaiEncounter(p);
        return;
    }
#endif

    o = tentukanOutcome(karmaEfektif(p), 0);
    s = acak(0, JUMLAH_STAT - 1);
    ubahStat(p, s, deltaOutcome(o));
    printf("menjalani momen santai - %s (%s %+d).\n",
           namaOutcome(o), NAMA_STAT[s], deltaOutcome(o));
}
