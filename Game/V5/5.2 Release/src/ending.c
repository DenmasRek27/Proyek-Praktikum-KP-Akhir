#include <stdio.h>
#include "ending.h"
#include "util.h"

Ending cekGagal(const Player *p) {
    if (p->stat[STAT_KESEHATAN] <= 0) return ENDING_GAGAL_KESEHATAN;
    if (p->stat[STAT_MENTAL] <= 0)    return ENDING_GAGAL_MENTAL;
    if (p->stat[STAT_KEKAYAAN] <= 0)  return ENDING_GAGAL_MISKIN;
    return ENDING_NONE;
}

Ending cekMenang(const Player *p) {
    int i, seimbang = 1;
    if (p->umur < UMUR_MIN_MENANG) return ENDING_NONE;
#ifndef NO_V53
    {   /* Ending bertema: jalur dominan cukup tebal dan tubuh serta pikiran masih terjaga */
        int dom = jalurDominan(p->jalur);
        if (dom != JALUR_NONE && p->jalur[dom] >= JALUR_ENDING_MIN &&
            p->stat[STAT_KESEHATAN] >= 30 && p->stat[STAT_MENTAL] >= 30)
            return (Ending)(ENDING_JALUR_AWAL + dom);
    }
#endif

    /* Komunitas: dikenal warga dan hidup stabil */
    if (p->stat[STAT_REPUTASI] >= 65 && p->stat[STAT_KESEHATAN] >= 40 &&
        p->stat[STAT_MENTAL] >= 40 && p->stat[STAT_KEKAYAAN] >= 40)
        return ENDING_KOMUNITAS;

    /* Mandiri: semua stat seimbang di atas 55 */
    for (i = 0; i < JUMLAH_STAT; i++)
        if (p->stat[i] < 55) seimbang = 0;
    if (seimbang) return ENDING_MANDIRI;

    return ENDING_BERTAHAN;
}

#ifndef NO_V53
static const char *TEKS_JALUR[JUMLAH_JALUR] = {
    "Kamu menutup mata dengan tangan yang masih mengingat berat pedang. Para pemuda yang dulu kaulatih menjaga jalan perbatasan, dan tak ada lagi yang berani mengganggu desa ini.",
    "Pondok obatmu tak pernah sepi sampai hari terakhir. Orang yang kausembuhkan menanam daun-daun yang sama di halaman mereka, dan tanah perbatasan tak pernah lagi kekurangan penawar.",
    "Kitab-kitabmu tersimpan di balai desa. Anak-anak yang membacanya menulis kitab mereka sendiri, dan nama desa ini tertulis lebih lama daripada nama siapa pun yang pernah memimpinnya.",
    "Pasar desa kini ramai sepanjang tahun, dan kafilah dari jauh menyebut namamu bersama harga yang jujur. Kamu pergi dengan kantong yang ringan dan buku utang yang bersih.",
    "Jalan-jalan yang kauinjak kini punya nama dan tanda. Kafilah, pengantar surat, dan pengembara melewatinya tanpa tahu siapa yang pertama menapakinya. Itu sudah cukup bagimu.",
    "Lentera di kuil tak pernah padam sejak kamu menjaganya. Roh-roh di tanah perbatasan tenang, dan warga menyalakan lilin di depan pintu mereka setiap senja untuk mengenangmu."
};
static const char *JUDUL_JALUR[JUMLAH_JALUR] = {
    "Pedang yang Menjaga", "Tangan yang Menyembuhkan", "Kitab untuk Generasi",
    "Pasar yang Hidup", "Jejak yang Tak Hilang", "Nyala yang Tak Padam"
};
#endif

void tampilEnding(Ending e) {
    printf("\n========== TAMAT ==========\n");
    switch (e) {
        case ENDING_GAGAL_KESEHATAN:
            printf("Tubuhmu kolaps oleh luka dan penyakit. Kamu tak bangun lagi.\n"); break;
        case ENDING_GAGAL_MENTAL:
            printf("Pikiranmu runtuh. Orang desa melihatmu mengigau di tengah hutan.\n"); break;
        case ENDING_GAGAL_MISKIN:
            printf("Kamu jatuh miskin dan kelaparan tanpa ada yang menolong.\n"); break;
        case ENDING_MANDIRI:
            printf("Hidup Mandiri Seimbang: kamu bertahan sendiri dengan tubuh, pikiran, dan harta terjaga.\n"); break;
        case ENDING_KOMUNITAS:
            printf("Membaur Menjadi Rakyat Biasa: kamu menemukan tempat dan peran di tengah komunitas.\n"); break;
        case ENDING_BERTAHAN:
            printf("Kamu mencapai umur 106. Hidupmu panjang, meski tak menonjol.\n"); break;
        default:
#ifndef NO_V53
            if (e >= ENDING_JALUR_AWAL && e < ENDING_JUMLAH) printf("%s: %s\n", namaEnding(e), TEKS_JALUR[e - ENDING_JALUR_AWAL]);
#endif
            break;
    }
}

#ifndef NO_V53
const char *namaEnding(Ending e) {
    switch (e) {
    case ENDING_GAGAL_KESEHATAN: return "Tubuh yang Menyerah";
    case ENDING_GAGAL_MENTAL:    return "Pikiran yang Runtuh";
    case ENDING_GAGAL_MISKIN:    return "Jatuh dan Terlupakan";
    case ENDING_MANDIRI:         return "Hidup Mandiri Seimbang";
    case ENDING_KOMUNITAS:       return "Membaur Menjadi Rakyat Biasa";
    case ENDING_BERTAHAN:        return "Hidup Panjang yang Biasa";
    default: break;
    }
    if (e >= ENDING_JALUR_AWAL && e < ENDING_JUMLAH) return JUDUL_JALUR[e - ENDING_JALUR_AWAL];
    return "";
}
#else
const char *namaEnding(Ending e) { (void)e; return ""; }
#endif
