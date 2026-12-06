#include "aksi.h"
#include "aksi_makro.h"

/* Jalur Lentera: kuil senja -> upacara malam -> penjaga nyala. (FLG_LENTERA1..3) */

const AksiCerita AKSI_LENTERA[] = {
 AKC(600, INDUK_PAGI, JALUR_LENTERA, 11, VIBE_BERKAH, LATAR_ALTAR,
     "duduk di kuil kecil saat senja turun.",
     "Patung di sudut ruangan tampak lebih hidup saat cahaya menipis."),
 AK2(601, 600, JALUR_LENTERA, 11, 1, VIBE_TENANG, LATAR_ALTAR, STAT_MENTAL, 3, 7, STAT_KEKAYAAN, 1, 3,
     "menyalakan lilin dan menatap nyalanya lama-lama.",
     "Nyalanya kecil dan keras kepala. Pikiranku ikut mengecil dan tenang."),
 AK2(602, 600, JALUR_LENTERA, 11, 1, VIBE_TENANG, LATAR_ALTAR, STAT_MENTAL, 2, 5, STAT_KESEHATAN, 1, 3,
     "melafalkan doa-doa pendek yang kuingat dari para tetua.",
     "Aku tidak selalu tahu artinya. Tapi bunyinya merapikan sesuatu di dalam dadaku."),
 AKM(603, 600, JALUR_LENTERA, 4, 11, 2, M_PASTI, VIBE_BERKAH, LATAR_ALTAR, 0, 0, 0, L_NONE,
     -1, FLG_LENTERA1, FLG_LENTERA1,
     FX2(STAT_MENTAL, 4, 4, STAT_REPUTASI, 2, 2), FXN,
     "meminta juru kunci kuil mengajariku bacaan pembuka upacara.",
     "Ia mengajarkannya perlahan, kata demi kata, seolah setiap kata bisa pecah."),

 AKM(604, INDUK_PAGI, JALUR_LENTERA, 0, 16, 0, M_CERITA, VIBE_BERKAH, LATAR_MALAM, 0, 0, 0, L_NONE,
     FLG_LENTERA1, -1, -1, FXN, FXN,
     "membantu persiapan upacara malam di kuil.",
     "Lentera-lentera berderet di halaman. Malam ini warga akan datang membawa harapan mereka."),
 AK2(605, 604, JALUR_LENTERA, 16, 1, VIBE_BERKAH, LATAR_MALAM, STAT_REPUTASI, 4, 8, STAT_KEKAYAAN, 2, 5,
     "menyiapkan sesaji dan menyalakan lentera bersama warga.",
     "Tangan-tangan yang biasanya sibuk berselisih kini bekerja berdampingan."),
 AKR(606, 604, JALUR_LENTERA, 16, 2, VIBE_WASPADA, LATAR_RERUNTUHAN,
     STAT_MENTAL, 5, 9, STAT_REPUTASI, 1, 3, STAT_MENTAL, -6, STAT_KESEHATAN, -3,
     "menyendiri semalaman di reruntuhan tua untuk mendengar bisikan.",
     "Angin membawa suara-suara yang terlalu mirip suaraku sendiri."),
 AKM(607, 604, JALUR_LENTERA, 5, 16, 2, M_RISIKO, VIBE_BERKAH, LATAR_ALTAR, 0, 0, 0, L_NONE,
     FLG_LENTERA1, FLG_LENTERA2, FLG_LENTERA2,
     FX2(STAT_REPUTASI, 5, 9, STAT_MENTAL, 3, 6), BD2(STAT_MENTAL, -5, STAT_REPUTASI, -3),
     "memimpin upacara malam purnama untuk seluruh desa.",
     "Seluruh halaman sunyi menunggu suaraku. Aku mulai, dan bacaannya mengalir sendiri."),

 AKM(608, INDUK_PAGI, JALUR_LENTERA, 0, 46, 0, M_CERITA, VIBE_BERKAH, LATAR_ALTAR, 0, 0, 0, L_NONE,
     FLG_LENTERA2, -1, -1, FXN, FXN,
     "menjaga kuil dan nyala lentera yang tak boleh padam.",
     "Minyaknya harus dituang tiap pagi. Pekerjaan kecil yang menjaga hal yang sangat besar."),
 AK2(609, 608, JALUR_LENTERA, 46, 1, VIBE_TENANG, LATAR_ALTAR, STAT_MENTAL, 4, 8, STAT_KEKAYAAN, 2, 4,
     "bermeditasi di dekat api suci sampai pagi.",
     "Pikiranku mengendap seperti lumpur di air yang dibiarkan diam."),
 AKM(610, 608, JALUR_LENTERA, 2, 46, 1, M_NORMAL, VIBE_DUKA, LATAR_MALAM, 0, 0, 2, L_NONE, -1, -1, -1,
     FX2(STAT_REPUTASI, 5, 9, STAT_KEKAYAAN, 2, 5), FXN,
     "menemani warga yang berduka melewati malam-malam panjang.",
     "Aku tidak berkata banyak. Duduk di dekat mereka rupanya lebih berarti daripada kata-kata."),
 AKM(611, 608, JALUR_LENTERA, 6, 46, 2, M_RISIKO, VIBE_BERKAH, LATAR_ALTAR, 0, 0, 0, L_NONE,
     FLG_LENTERA2, FLG_LENTERA3, FLG_LENTERA3,
     FX2(STAT_REPUTASI, 6, 10, STAT_MENTAL, 6, 10), BD2(STAT_MENTAL, -8, STAT_KESEHATAN, -4),
     "menyalakan lentera besar untuk menenangkan roh-roh di tanah perbatasan.",
     "Api itu menjulang setinggi dada, dan untuk pertama kalinya aku merasa ditemani."),
};

const int JUMLAH_AKSI_LENTERA = (int)(sizeof AKSI_LENTERA / sizeof AKSI_LENTERA[0]);
