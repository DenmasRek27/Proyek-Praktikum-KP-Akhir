#include "ending.h"

Ending cekGagal(const Player *p) {
    if (p->stat[STAT_KESEHATAN] <= 0) return ENDING_GAGAL_KESEHATAN;
    if (p->stat[STAT_MENTAL] <= 0)    return ENDING_GAGAL_MENTAL;
    if (p->stat[STAT_KEKAYAAN] <= 0)  return ENDING_GAGAL_MISKIN;
    return ENDING_NONE;
}

Ending cekMenang(const Player *p) {
    int i, seimbang = 1, dom;
    if (p->umur < UMUR_MIN_MENANG) return ENDING_NONE;

    /* Bertema: jalur dominan cukup tebal dan tubuh serta pikiran masih terjaga */
    dom = jalurDominan(p->jalur);
    if (dom != JALUR_NONE && p->jalur[dom] >= JALUR_ENDING_MIN &&
        p->stat[STAT_KESEHATAN] >= 30 && p->stat[STAT_MENTAL] >= 30)
        return (Ending)(ENDING_JALUR_AWAL + dom);

    /* Komunitas: dikenal warga dan hidup stabil */
    if (p->stat[STAT_REPUTASI] >= 65 && p->stat[STAT_KESEHATAN] >= 40 &&
        p->stat[STAT_MENTAL] >= 40 && p->stat[STAT_KEKAYAAN] >= 40)
        return ENDING_KOMUNITAS;

    /* Mandiri: semua stat seimbang 50 ke atas */
    for (i = 0; i < JUMLAH_STAT; i++)
        if (p->stat[i] < 50) seimbang = 0;
    if (seimbang) return ENDING_MANDIRI;

    return ENDING_BERTAHAN;
}

static const char *TEKS_JALUR[JUMLAH_JALUR] = {
    "Aku menutup mata dengan tangan yang masih mengingat berat pedang. Para pemuda yang dulu kulatih berdiri menjaga jalan perbatasan, dan tak ada lagi yang berani mengganggu desa ini.",
    "Pondok obatku tak pernah sepi sampai hari terakhir. Orang yang kusembuhkan menanam daun-daun yang sama di halaman mereka, dan tanah perbatasan ini tak pernah lagi kekurangan penawar.",
    "Kitab-kitabku tersimpan di balai desa. Anak-anak yang membacanya menulis kitab mereka sendiri, dan nama desa ini tertulis lebih lama daripada nama siapa pun yang pernah memimpinnya.",
    "Pasar desa kini ramai sepanjang tahun, dan kafilah dari jauh menyebut namaku bersama harga yang jujur. Aku pergi dengan kantong yang ringan dan buku utang yang bersih.",
    "Jalan-jalan yang kuinjak kini punya nama dan tanda. Kafilah, pengantar surat, dan pengembara melewatinya tanpa tahu siapa yang pertama kali menapakinya. Itu sudah cukup bagiku.",
    "Lentera di kuil tak pernah padam sejak aku menjaganya. Roh-roh di tanah perbatasan tenang, dan warga menyalakan lilin di depan pintu mereka setiap senja untuk mengenangku."
};
static const char *JUDUL_JALUR[JUMLAH_JALUR] = {
    "Pedang yang Menjaga", "Tangan yang Menyembuhkan", "Kitab untuk Generasi",
    "Pasar yang Hidup", "Jejak yang Tak Hilang", "Nyala yang Tak Padam"
};

const char *teksEnding(Ending e) {
    switch (e) {
    case ENDING_GAGAL_KESEHATAN: return "Tubuhku kolaps oleh luka dan penyakit. Aku tak bangun lagi.";
    case ENDING_GAGAL_MENTAL:    return "Pikiranku runtuh. Orang desa melihatku mengigau di hutan.";
    case ENDING_GAGAL_MISKIN:    return "Aku jatuh miskin dan kelaparan tanpa ada yang menolong.";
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
    case ENDING_GAGAL_MISKIN:    return "Jatuh dan Terlupakan";
    case ENDING_MANDIRI:         return "Hidup Mandiri Seimbang";
    case ENDING_KOMUNITAS:       return "Membaur Menjadi Rakyat Biasa";
    case ENDING_BERTAHAN:        return "Hidup Panjang yang Biasa";
    default: break;
    }
    if (e >= ENDING_JALUR_AWAL && e < ENDING_JUMLAH) return JUDUL_JALUR[e - ENDING_JALUR_AWAL];
    return "";
}
