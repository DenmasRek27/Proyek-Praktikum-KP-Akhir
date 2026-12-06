#include "aksi.h"
#include "aksi_makro.h"

/* Jalur Pedang: lapangan latihan -> penjaga jalan -> guru para pemuda.
 * Tingkat 1/2/3 diberikan oleh baris milestone (FLG_PEDANG1..3). */

const AksiCerita AKSI_PEDANG[] = {
 AKC(100, INDUK_PAGI, JALUR_PEDANG, 11, VIBE_TARUNG, LATAR_DESA,
     "menghampiri lapangan latihan di pinggir desa.",
     "Beberapa pemuda mengayun tongkat kayu. Seorang bekas penjaga tua mengawasi mereka."),
 AK2(101, 100, JALUR_PEDANG, 11, 1, VIBE_TARUNG, LATAR_DESA, STAT_KESEHATAN, 2, 5, STAT_KEKAYAAN, 1, 3,
     "berlatih mengayun pedang kayu sampai lenganku gemetar.",
     "Ayunanku kaku, tapi pria tua itu mengangguk satu kali."),
 AKR(102, 100, JALUR_PEDANG, 11, 1, VIBE_TARUNG, LATAR_DESA,
     STAT_REPUTASI, 4, 9, STAT_MENTAL, 1, 3, STAT_KESEHATAN, -4, STAT_REPUTASI, -3,
     "menantang seorang pemuda berduel dengan tongkat.",
     "Tongkat kami beradu keras. Semua orang berhenti menonton."),
 AKM(103, 100, JALUR_PEDANG, 4, 11, 2, M_PASTI, VIBE_TARUNG, LATAR_DESA, 0, 0, 0, L_NONE,
     -1, FLG_PEDANG1, FLG_PEDANG1,
     FX2(STAT_REPUTASI, 3, 3, STAT_MENTAL, 2, 2), FXN,
     "memohon pria tua itu mengajariku dasar bertarung.",
     "Ia menolak tiga kali, lalu menyerahkan pedang tumpul dan berkata: mulai dari kuda-kuda."),

 AKM(104, INDUK_PAGI, JALUR_PEDANG, 0, 16, 0, M_CERITA, VIBE_WASPADA, LATAR_PERBATASAN, 0, 0, 0, L_NONE,
     FLG_PEDANG1, -1, -1, FXN, FXN,
     "menemui para penjaga jalan di pos perbatasan.",
     "Mereka menatapku dari atas ke bawah, lalu menggeser tempat duduk di dekat api."),
 AKE(105, 104, JALUR_PEDANG, 16, 2, VIBE_TARUNG, LATAR_PERBATASAN, 40, STAT_KEKAYAAN, 6, 14,
     "berpatroli menyusuri jalan perbatasan bersama mereka.",
     "Kami berjalan dalam diam, telinga menangkap setiap ranting yang patah."),
 AKR(106, 104, JALUR_PEDANG, 16, 2, VIBE_TARUNG, LATAR_BAHAYA,
     STAT_REPUTASI, 6, 12, STAT_KEKAYAAN, 2, 5, STAT_KESEHATAN, -7, STAT_MENTAL, -3,
     "menghadang gerombolan pencuri ternak di tikungan jalan.",
     "Mereka lebih banyak dariku, tapi mereka tidak menyangka ada yang menunggu."),
 AKM(107, 104, JALUR_PEDANG, 5, 16, 2, M_RISIKO, VIBE_TARUNG, LATAR_PERBATASAN, 0, 0, 0, L_NONE,
     FLG_PEDANG1, FLG_PEDANG2, FLG_PEDANG2,
     FX2(STAT_REPUTASI, 6, 10, STAT_KEKAYAAN, 3, 6), BD2(STAT_KESEHATAN, -6, STAT_MENTAL, -3),
     "mengikuti ujian ketua penjaga jalan.",
     "Ia menguji kuda-kudaku dari tiga arah sekaligus, tanpa memberi aba-aba."),

 AKM(108, INDUK_PAGI, JALUR_PEDANG, 0, 46, 0, M_CERITA, VIBE_TARUNG, LATAR_DESA, 0, 0, 0, L_NONE,
     FLG_PEDANG2, -1, -1, FXN, FXN,
     "kembali ke lapangan latihan, kini sebagai orang yang dipanggil guru.",
     "Lapangan itu masih sama. Yang berubah hanya ukuran tongkat di tangan anak-anak."),
 AK2(109, 108, JALUR_PEDANG, 46, 1, VIBE_TENANG, LATAR_DESA, STAT_REPUTASI, 5, 10, STAT_KEKAYAAN, 3, 6,
     "melatih para pemuda desa sampai senja.",
     "Aku membenarkan kuda-kuda mereka satu per satu, seperti dulu dibenarkan padaku."),
 AKE(110, 108, JALUR_PEDANG, 46, 2, VIBE_TARUNG, LATAR_HUTAN, 60, STAT_KEKAYAAN, 8, 16,
     "memburu beruang tua yang meresahkan ladang warga.",
     "Jejaknya sebesar telapak tanganku. Aku mengikutinya dengan napas tertahan."),
 AKM(111, 108, JALUR_PEDANG, 6, 46, 2, M_RISIKO, VIBE_TARUNG, LATAR_DESA, 0, 0, 0, L_NONE,
     FLG_PEDANG2, FLG_PEDANG3, FLG_PEDANG3,
     FX2(STAT_REPUTASI, 8, 12, STAT_MENTAL, 3, 6), BD2(STAT_KESEHATAN, -8, STAT_REPUTASI, -3),
     "menerima tantangan duel dari penjaga muda yang berbakat.",
     "Ia cepat. Aku tahu bahwa ini bukan duel untuk menang, tapi untuk menutup sebuah cerita."),
};

const int JUMLAH_AKSI_PEDANG = (int)(sizeof AKSI_PEDANG / sizeof AKSI_PEDANG[0]);
