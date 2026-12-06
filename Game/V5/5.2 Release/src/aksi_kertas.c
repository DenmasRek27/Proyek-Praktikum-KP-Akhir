#include "aksi.h"
#include "aksi_makro.h"

/* Jalur Kertas: juru tulis -> catatan pribadi -> kitab. (FLG_KERTAS1..3) */

const AksiCerita AKSI_KERTAS[] = {
 AKC(300, INDUK_PAGI, JALUR_KERTAS, 6, VIBE_BERKAH, LATAR_DESA,
     "menumpang membaca di rumah juru tulis desa.",
     "Rak-raknya miring karena beban gulungan. Ia mengangkat alis, tapi tidak mengusirku."),
 AK2(301, 300, JALUR_KERTAS, 6, 1, VIBE_BERKAH, LATAR_DESA, STAT_MENTAL, 3, 7, STAT_KEKAYAAN, 1, 3,
     "menyalin huruf-huruf dari buku kontrak tua.",
     "Huruf pertamaku miring seperti pagar rusak. Huruf kesepuluh hampir rapi."),
 AK2(302, 300, JALUR_KERTAS, 6, 1, VIBE_KERJA, LATAR_DESA, STAT_MENTAL, 2, 5, STAT_KEKAYAAN, 2, 4,
     "membantu mencatat hasil panen warga.",
     "Angka-angka yang kutulis membuat orang dewasa berhenti berdebat."),
 AKM(303, 300, JALUR_KERTAS, 4, 6, 2, M_PASTI, VIBE_BERKAH, LATAR_DESA, 0, 0, 0, L_NONE,
     -1, FLG_KERTAS1, FLG_KERTAS1,
     FX2(STAT_MENTAL, 4, 4, STAT_REPUTASI, 2, 2), FXN,
     "memohon juru tulis mengajariku menulis dengan benar.",
     "Ia menyodorkan sepotong arang dan secarik kulit kayu. Pelajaran pertamanya: nama sendiri."),

 AKM(304, INDUK_PAGI, JALUR_KERTAS, 0, 16, 0, M_CERITA, VIBE_BERKAH, LATAR_DESA, 0, 0, 0, L_NONE,
     FLG_KERTAS1, -1, -1, FXN, FXN,
     "membuka buku catatanku sendiri dan mulai menulis.",
     "Halaman kosongnya terasa menuntut. Aku menarik napas dan memilih kalimat pertama."),
 AK2(305, 304, JALUR_KERTAS, 16, 1, VIBE_KERJA, LATAR_DESA, STAT_KEKAYAAN, 2, 6, STAT_REPUTASI, 2, 4,
     "menuliskan surat untuk warga yang tidak bisa menulis.",
     "Mereka mendiktekan rindu dan utang dengan nada yang sama. Aku menuliskan keduanya."),
 AKR(306, 304, JALUR_KERTAS, 16, 2, VIBE_WASPADA, LATAR_RERUNTUHAN,
     STAT_MENTAL, 5, 9, STAT_REPUTASI, 2, 4, STAT_KESEHATAN, -4, STAT_MENTAL, -4,
     "menyusuri reruntuhan tua demi menyalin prasasti di dindingnya.",
     "Lumut menutup separuh huruf. Aku mengerik dengan kuku sambil mendengar batu bergeser."),
 AKM(307, 304, JALUR_KERTAS, 5, 16, 2, M_RISIKO, VIBE_BERKAH, LATAR_DESA, 0, 0, 0, L_NONE,
     FLG_KERTAS1, FLG_KERTAS2, FLG_KERTAS2,
     FX2(STAT_REPUTASI, 6, 10, STAT_MENTAL, 3, 5), BD2(STAT_MENTAL, -4, STAT_REPUTASI, -3),
     "menyusun sejarah desa dan menyerahkannya pada kepala desa.",
     "Ia membaca pelan sekali, bibirnya bergerak, lalu menanyakan siapa yang mengajariku."),

 AKM(308, INDUK_PAGI, JALUR_KERTAS, 0, 46, 0, M_CERITA, VIBE_BERKAH, LATAR_DESA, 0, 0, 0, L_NONE,
     FLG_KERTAS2, -1, -1, FXN, FXN,
     "menyambut murid-murid yang datang membawa papan tulis kecil.",
     "Beberapa dari mereka belum setinggi mejaku, tapi matanya lapar seperti mataku dulu."),
 AK2(309, 308, JALUR_KERTAS, 46, 1, VIBE_TENANG, LATAR_DESA, STAT_REPUTASI, 5, 9, STAT_KEKAYAAN, 3, 6,
     "mengajar murid-muridku di balai desa.",
     "Mereka bertanya hal-hal yang tidak kuketahui jawabannya. Aku suka itu."),
 AK2(310, 308, JALUR_KERTAS, 46, 1, VIBE_BERKAH, LATAR_DESA, STAT_MENTAL, 5, 9, STAT_KEKAYAAN, 2, 5,
     "menyempurnakan kitab catatanku bab demi bab.",
     "Aku mencoret lebih banyak daripada yang kutulis. Itu pertanda baik."),
 AKM(311, 308, JALUR_KERTAS, 6, 46, 2, M_RISIKO, VIBE_BERKAH, LATAR_DESA, 0, 0, 0, L_NONE,
     FLG_KERTAS2, FLG_KERTAS3, FLG_KERTAS3,
     FX2(STAT_REPUTASI, 8, 12, STAT_MENTAL, 4, 6), BD2(STAT_MENTAL, -6, STAT_REPUTASI, -4),
     "membacakan kitabku di depan para tetua.",
     "Suaraku bergetar di halaman pertama. Di halaman terakhir, tidak ada yang batuk."),
};

const int JUMLAH_AKSI_KERTAS = (int)(sizeof AKSI_KERTAS / sizeof AKSI_KERTAS[0]);
