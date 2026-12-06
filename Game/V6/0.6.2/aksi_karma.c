#include "aksi.h"
#include "aksi_makro.h"

/* V6: kejadian yang dibuka oleh karma (FLG_BAIK/BURUK/KEJAM diatur otomatis) + sub-kejadian baru. */

const Aksi AKSI_KARMA[] = {
/* ---- Karma baik (> +15): warga menolong ---- */
 AKM(800, INDUK_ACAK, JALUR_NONE, 0, 6, 0, M_CERITA, VIBE_BERKAH, BG_DESA, 0, 0, 0, L_NONE,
     FLG_BAIK, -1, -1, FXN, FXN,
     "didatangi warga yang ingin membalas budi.",
     "Beberapa warga berdiri di depan pintuku membawa bingkisan kecil. Mereka masih mengingat kebaikanku."),
 AKM(801, 800, JALUR_NONE, 0, 6, 0, M_NORMAL, VIBE_BERKAH, BG_DESA, 0, 0, 1, L_NONE, -1, -1, -1,
     FX2(STAT_REPUTASI, 3, 6, STAT_KEKAYAAN, 3, 7), FXN,
     "menerima bingkisan mereka dengan rendah hati.",
     "Isinya sederhana: hasil kebun, sepotong kain, dan beberapa koin."),
 AKM(802, 800, JALUR_NONE, 0, 6, 0, M_NORMAL, VIBE_TENANG, BG_DESA, 0, 0, 2, L_NONE, -1, -1, -1,
     FX2(STAT_MENTAL, 3, 6, STAT_REPUTASI, 2, 4), FXN,
     "mengajak mereka makan bersama di halamanku.",
     "Kami makan sampai lilin habis. Malam itu rumahku tidak terasa sepi."),

/* ---- Karma buruk (<= -20) ---- */
 AKM(803, INDUK_ACAK, JALUR_NONE, 0, 6, 0, M_CERITA, VIBE_WASPADA, BG_DESA, 0, 0, 0, L_NONE,
     FLG_BURUK, -1, -1, FXN, FXN,
     "mendengar bisik-bisik warga setiap kali aku lewat.",
     "Percakapan berhenti saat aku mendekat, lalu mulai lagi saat aku menjauh."),
 AKM(804, 803, JALUR_NONE, 0, 6, 0, M_RISIKO, VIBE_WASPADA, BG_DESA, 0, 0, 0, L_NONE, -1, -1, -1,
     FX1(STAT_MENTAL, 2, 4), BD1(STAT_REPUTASI, -4),
     "membalas tatapan mereka tanpa gentar.",
     "Aku tidak menunduk. Entah mereka kagum, entah makin takut padaku."),
 AKM(805, 803, JALUR_NONE, 0, 6, 0, M_NORMAL, VIBE_BERKAH, BG_DESA, 0, 0, 3, L_NONE, -1, -1, -1,
     FX1(STAT_REPUTASI, 3, 6), FXN,
     "mencoba memperbaiki namaku dengan membantu mereka.",
     "Beberapa pintu tetap tertutup. Satu atau dua terbuka sedikit."),

/* ---- Karma gelap (<= -35): jalan gelap + tanda Buronan ---- */
 AKM(806, INDUK_ACAK, JALUR_NONE, 0, 16, 0, M_CERITA, VIBE_TARUNG, BG_BAHAYA, 0, 0, 0, L_NONE,
     FLG_KEJAM, -1, -1, FXN, FXN,
     "didatangi kelompok gelap yang mengajak merampok kafilah.",
     "Mereka tahu namaku dan tahu apa yang sudah kulakukan. Mereka tidak bertanya apakah aku mau."),
 AKM(807, 806, JALUR_NONE, 0, 16, 1, M_RISIKO, VIBE_TARUNG, BG_BAHAYA, 40, 0, -5, L_NONE, -1, -1, -1,
     FX1(STAT_KEKAYAAN, 12, 20), BD2(STAT_KESEHATAN, -6, STAT_REPUTASI, -5),
     "ikut merampas kafilah itu bersama mereka.",
     "Jeritan dan debu bercampur. Aku mengambil bagianku tanpa menoleh."),
 AK1(808, 806, JALUR_NONE, 16, 0, VIBE_TENANG, BG_DESA, STAT_MENTAL, 1, 2,
     "menolak dan pergi sebelum mereka menahanku.",
     "Tidak ada yang mengejar. Mungkin mereka hanya menunggu."),

/* ---- Karma sangat baik (> +30): kejadian berkah ---- */
 AKM(816, INDUK_ACAK, JALUR_NONE, 0, 6, 0, M_CERITA, VIBE_BERKAH, BG_DESA, 0, 0, 0, L_NONE,
     FLG_BERKAH, -1, -1, FXN, FXN,
     "merasakan nasib baik menyertai langkahku hari ini.",
     "Burung-burung berkicau lebih dulu dariku. Seakan jalan membukakan dirinya setiap aku lewat."),
 AKM(817, 816, JALUR_NONE, 0, 6, 0, M_NORMAL, VIBE_BERKAH, BG_DESA, 0, 0, 2, L_RAMUAN, -1, -1, -1,
     FX2(STAT_MENTAL, 4, 8, STAT_KESEHATAN, 3, 6), FXN,
     "menyusuri jalan itu dan menerima apa pun yang kutemukan.",
     "Di tepi jalan ada kantong kecil yang ditinggalkan seseorang, berisi ramuan dan sepucuk salam."),
 AKM(818, 816, JALUR_NONE, 0, 6, 0, M_NORMAL, VIBE_TENANG, BG_DESA, 0, 0, 2, L_NONE, -1, -1, -1,
     FX2(STAT_REPUTASI, 4, 8, STAT_KEKAYAAN, 2, 5), FXN,
     "membagikan keberuntungan itu pada warga yang kutemui.",
     "Mereka menolak sedikit, lalu menerima. Sorenya, ada yang menaruh roti hangat di ambang pintuku."),

/* ---- Sub-kejadian baru ---- */
 AKC(810, INDUK_SUB, JALUR_NONE, 6, VIBE_BERKAH, BG_SUNGAI,
     "melihat sesuatu berkilau di dasar sungai dangkal.",
     "Di antara kerikil, sesuatu memantulkan cahaya. Arusnya cukup tenang untuk diraih."),
 AKM(811, 810, JALUR_NONE, 0, 6, 1, M_RISIKO, VIBE_BERKAH, BG_SUNGAI, 0, 0, 0, L_BAHAN, -1, -1, -1,
     FX1(STAT_KEKAYAAN, 5, 10), BD1(STAT_KESEHATAN, -3),
     "menceburkan diri dan meraihnya.",
     "Dingin menggigit kakiku, tapi jariku menutup di sekeliling benda itu."),
 AKC(812, 810, JALUR_NONE, 6, VIBE_TENANG, BG_SUNGAI,
     "membiarkannya tetap di dasar sungai.",
     "Tidak semua yang berkilau perlu dimiliki."),

 AKC(813, INDUK_SUB, JALUR_AKAR, 6, VIBE_BERKAH, BG_HUTAN,
     "menemukan jamur berpendar di kaki pohon tua.",
     "Tudungnya berpendar lembut di tempat teduh. Bau tanahnya pekat."),
 AKL(814, 813, JALUR_AKAR, 6, 1, VIBE_BERKAH, BG_HUTAN, 0, L_RAMUAN_BAHAN,
     "memetiknya dengan hati-hati dan memasukkannya ke tas.",
     "Aku memilih yang paling segar dan meninggalkan sisanya tumbuh."),
 AKC(815, 813, JALUR_NONE, 6, VIBE_TENANG, BG_HUTAN,
     "membiarkannya tumbuh dan melanjutkan langkah.",
     "Hutan ini lebih tahu apa yang ia lakukan."),
};

const int JUMLAH_AKSI_KARMA = (int)(sizeof AKSI_KARMA / sizeof AKSI_KARMA[0]);
