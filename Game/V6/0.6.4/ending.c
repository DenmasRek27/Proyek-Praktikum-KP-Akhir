#include <stdio.h>
#include "ending.h"
#include "util.h"

#define EMAS_ENDING_TAMBANG 40      /* ending Penambang menuntut harta, bukan sekadar galian */

/* Emas 0 bukan lagi kegagalan: hanya kelaparan harian (lihat game.c). */
Ending cekGagal(const Player *p) {
    if (p->stat[STAT_KESEHATAN] <= 0) return ENDING_GAGAL_KESEHATAN;
    if (p->stat[STAT_MENTAL] <= 0)    return ENDING_GAGAL_MENTAL;
    return ENDING_NONE;
}

Ending cekMenang(const Player *p) {
    int i, seimbang = 1, dom;
    if (p->umur < UMUR_MIN_MENANG) return ENDING_NONE;
    if (punyaFlag(p, FLG_TANDA)) return ENDING_BURONAN;      /* tanda permanen dari karma <= KARMA_GELAP */
    dom = jalurDominan(p->jalur);
    if (dom != JALUR_NONE && p->jalur[dom] >= JALUR_ENDING_MIN &&
        p->stat[STAT_KESEHATAN] >= 30 && p->stat[STAT_MENTAL] >= 30 &&
        (dom != JALUR_TAMBANG || p->stat[STAT_KEKAYAAN] >= EMAS_ENDING_TAMBANG))   /* penambang tanpa harta bukan penambang */
        return (Ending)(ENDING_JALUR_AWAL + dom);
    if (p->stat[STAT_REPUTASI] >= 65 && p->stat[STAT_KESEHATAN] >= 40 &&
        p->stat[STAT_MENTAL] >= 40 && p->stat[STAT_KEKAYAAN] >= 40)
        return ENDING_KOMUNITAS;
    for (i = 0; i < JUMLAH_STAT; i++) if (p->stat[i] < 50) seimbang = 0;
    if (seimbang) return ENDING_MANDIRI;
    return ENDING_BERTAHAN;
}

static const char *TEKS_JALUR[JUMLAH_JALUR] = {
    "Aku menutup mata dengan tangan yang masih mengingat berat pedang. Para pemuda yang dulu kulatih berdiri menjaga jalan perbatasan, dan tak ada lagi yang berani mengganggu desa ini.",
    "Pondok obatku tak pernah sepi sampai hari terakhir. Orang yang kusembuhkan menanam daun-daun yang sama di halaman mereka, dan tanah perbatasan ini tak pernah lagi kekurangan penawar.",
    "Kitab-kitabku tersimpan di balai desa. Anak-anak yang membacanya menulis kitab mereka sendiri, dan nama desa ini tertulis lebih lama daripada nama siapa pun yang pernah memimpinnya.",
    "Pasar desa kini ramai sepanjang tahun, dan kafilah dari jauh menyebut namaku bersama harga yang jujur. Aku pergi dengan kantong yang ringan dan buku utang yang bersih.",
    "Jalan-jalan yang kuinjak kini punya nama dan tanda. Kafilah, pengantar surat, dan pengembara melewatinya tanpa tahu siapa yang pertama kali menapakinya. Itu sudah cukup bagiku.",
    "Lentera di kuil tak pernah padam sejak aku menjaganya. Roh-roh di tanah perbatasan tenang, dan warga menyalakan lilin di depan pintu mereka setiap senja untuk mengenangku.",
    "Gudang-gudangku penuh peti bijih yang sudah kutimbang dan kucatat sampai butir terakhir. Aku menutup mata di antara tumpukan harta yang kugali dengan tanganku sendiri. Orang bilang kekayaan tak terbawa mati, tapi mereka tak pernah melihat betapa rapinya buku hitunganku."
};
static const char *JUDUL_JALUR[JUMLAH_JALUR] = {
    "Pedang yang Menjaga", "Tangan yang Menyembuhkan", "Kitab untuk Generasi",
    "Pasar yang Hidup", "Jejak yang Tak Hilang", "Nyala yang Tak Padam",
    "Penambang Tanah Perbatasan"
};

const char *teksEnding(Ending e) {
    switch (e) {
    case ENDING_GAGAL_KESEHATAN: return "Tubuhku sudah lemah oleh luka dan penyakit. Aku tak bangun lagi.";
    case ENDING_GAGAL_MENTAL:    return "Pemikiranku kacau. Orang desa melihatku mengigau di hutan.";
    case ENDING_BURONAN:         return "Namaku ditakuti di seluruh tanah perbatasan. Aku hidup sampai tua, tapi tak satu pun pintu kubuka tanpa menoleh ke belakang.";
    case ENDING_MANDIRI:         return "Aku bertahan sendiri, dengan tubuh, pikiran, dan harta yang terjaga. Tak ada yang berutang padaku, dan aku tak berutang pada siapa pun.";
    case ENDING_KOMUNITAS:       return "Aku menemukan tempat di tengah komunitas. Orang-orang menyapaku dengan namaku, dan itu terasa lebih berharga daripada apa pun yang bisa kutimbun.";
    case ENDING_BERTAHAN:        return "Aku mencapai umur 106. Hidupku panjang, meski tak menonjol, dan itu sendiri sudah sebuah kemenangan kecil.";
    default: break;
    }
    if (e >= ENDING_JALUR_AWAL && e < ENDING_JUMLAH) return TEKS_JALUR[e - ENDING_JALUR_AWAL];
    return "";
}

const char *namaEnding(Ending e) {
    switch (e) {
    case ENDING_GAGAL_KESEHATAN: return "Tubuh yang Menyerah";
    case ENDING_GAGAL_MENTAL:    return "Pikiran yang Runtuh";
    case ENDING_BURONAN:         return "Buronan Tanah Perbatasan";
    case ENDING_MANDIRI:         return "Hidup Mandiri Seimbang";
    case ENDING_KOMUNITAS:       return "Membaur Menjadi Rakyat Biasa";
    case ENDING_BERTAHAN:        return "Hidup Panjang yang Biasa";
    default: break;
    }
    if (e >= ENDING_JALUR_AWAL && e < ENDING_JUMLAH) return JUDUL_JALUR[e - ENDING_JALUR_AWAL];
    return "";
}

void tampilEnding(const Player *p, Ending e) {
    int j, k;
    printf("\n========== %s ==========\n", namaEnding(e));
    printf("%s\n", teksEnding(e));
    printf("\nUmur %d. Kesehatan %d, Mental %d, emas %d, Reputasi %d, Karma %d.\n", p->umur,
           p->stat[STAT_KESEHATAN], p->stat[STAT_MENTAL], p->stat[STAT_KEKAYAAN], p->stat[STAT_REPUTASI], p->karma);
    printf("Jalur hidupku:");
    for (j = 0; j < JUMLAH_JALUR; j++)
        printf(" %s %d (tingkat %d)%s", JALUR_SINGKAT[j], p->jalur[j], tierJalur(p, j), j + 1 < JUMLAH_JALUR ? "," : ".");
    printf("\n");
    if (e == ENDING_JALUR_AWAL + JALUR_TAMBANG) {
        int ore = 0;
        char bel[24];
        for (j = 0; j < JUMLAH_EQ; j++) ore += p->bahan[j];
        if (p->levelEq[EQ_BELIUNG] >= 0) snprintf(bel, sizeof bel, "Beliung Lv%d", p->levelEq[EQ_BELIUNG]);
        else snprintf(bel, sizeof bel, "tanpa Beliung");
        printf("Aset yang kutinggalkan: emas %d, %s, dan %d ore di gudang.\n", p->stat[STAT_KEKAYAAN], bel, ore);
    }
    if (e >= ENDING_JALUR_AWAL) {
        k = jalurKedua(p->jalur, e - ENDING_JALUR_AWAL);
        if (k != JALUR_NONE && p->jalur[k] >= 12) printf("Di dalam diriku juga hidup %s.\n", JALUR_SIFAT[k]);
    }
}
