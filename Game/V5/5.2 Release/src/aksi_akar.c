#include "aksi.h"
#include "aksi_makro.h"

/* Jalur Akar: nenek tabib -> kebun obat -> penawar wabah. (FLG_AKAR1..3) */

const AksiCerita AKSI_AKAR[] = {
 AKC(200, INDUK_PAGI, JALUR_AKAR, 6, VIBE_BERKAH, LATAR_DESA,
     "bertamu ke pondok nenek tabib di ujung desa.",
     "Rumahnya penuh bundel daun kering. Bau pahit dan manis bercampur di udara."),
 AKL(201, 200, JALUR_AKAR, 6, 1, VIBE_BERKAH, LATAR_DESA, 0, L_RAMUAN,
     "membantu menjemur dan memilah daun obat.",
     "Jemariku mulai bisa membedakan daun yang berguna dari yang beracun."),
 AK2(202, 200, JALUR_AKAR, 6, 1, VIBE_TENANG, LATAR_DESA, STAT_MENTAL, 2, 5, STAT_REPUTASI, 1, 3,
     "mendengarkan nenek tabib menyebut nama-nama tanaman.",
     "Ia mengulang tiap nama sampai aku bisa menyebutnya sambil memejamkan mata."),
 AKM(203, 200, JALUR_AKAR, 4, 6, 2, M_PASTI, VIBE_BERKAH, LATAR_DESA, 0, 0, 0, L_NONE,
     -1, FLG_AKAR1, FLG_AKAR1,
     FX2(STAT_MENTAL, 3, 3, STAT_REPUTASI, 3, 3), FXN,
     "meminta nenek tabib mengajariku merawat luka.",
     "Ia mencontohkan sekali, lalu memberiku kain bersih dan berkata: sekarang kamu."),

 AKM(204, INDUK_PAGI, JALUR_AKAR, 0, 16, 0, M_CERITA, VIBE_BERKAH, LATAR_PADANG, 0, 0, 0, L_NONE,
     FLG_AKAR1, -1, -1, FXN, FXN,
     "menggarap kebun obat kecil di belakang pondok.",
     "Tanahnya gembur. Tanaman yang kuberi nama masing-masing mulai menunjukkan tunasnya."),
 AK2(205, 204, JALUR_AKAR, 16, 1, VIBE_KERJA, LATAR_PADANG, STAT_KEKAYAAN, 4, 9, STAT_KESEHATAN, 1, 3,
     "membuat salep dan menjualnya pada warga.",
     "Salepku berbau tajam, tapi warga yang kakinya melepuh kembali dengan senyum."),
 AKL(206, 204, JALUR_AKAR, 16, 2, VIBE_BERKAH, LATAR_RERUNTUHAN, 15, L_RAMUAN_BAHAN,
     "mencari akar langka di sela batu reruntuhan.",
     "Akarnya melilit batu seperti jari. Aku menggalinya hati-hati supaya tak putus."),
 AKM(207, 204, JALUR_AKAR, 5, 16, 2, M_RISIKO, VIBE_BERKAH, LATAR_DESA, 0, 0, 0, L_NONE,
     FLG_AKAR1, FLG_AKAR2, FLG_AKAR2,
     FX2(STAT_REPUTASI, 6, 10, STAT_MENTAL, 2, 4), BD2(STAT_KESEHATAN, -5, STAT_MENTAL, -3),
     "merawat warga yang terserang demam berkepanjangan.",
     "Aku tidur seadanya di samping dipan mereka, dan menghitung napas yang naik turun."),

 AKM(208, INDUK_PAGI, JALUR_AKAR, 0, 46, 0, M_CERITA, VIBE_BERKAH, LATAR_DESA, 0, 0, 0, L_NONE,
     FLG_AKAR2, -1, -1, FXN, FXN,
     "membuka pintu pondok obat yang kini jadi milikku.",
     "Antrean di halaman sudah ada sebelum matahari terbit."),
 AK2(209, 208, JALUR_AKAR, 46, 1, VIBE_BERKAH, LATAR_DESA, STAT_REPUTASI, 5, 10, STAT_KESEHATAN, 2, 4,
     "mengobati orang-orang dari desa seberang.",
     "Ada yang datang berjalan kaki dua hari hanya untuk mendengar aku berkata: tidak apa-apa."),
 AKL(210, 208, JALUR_AKAR, 46, 2, VIBE_BERKAH, LATAR_PADANG, 0, L_RAMUAN_BAHAN,
     "meracik ramuan dalam jumlah besar dari persediaan musim ini.",
     "Kuali besar mendidih dari pagi. Uapnya mewangi sampai ke jalan."),
 AKM(211, 208, JALUR_AKAR, 6, 46, 2, M_RISIKO, VIBE_BERKAH, LATAR_DESA, 0, 0, 0, L_NONE,
     FLG_AKAR2, FLG_AKAR3, FLG_AKAR3,
     FX2(STAT_REPUTASI, 8, 12, STAT_KESEHATAN, 3, 6), BD2(STAT_KESEHATAN, -8, STAT_MENTAL, -4),
     "meracik penawar untuk wabah yang mulai menyebar.",
     "Sepuluh kali aku gagal. Yang kesebelas, bau pahitnya berubah dan aku tahu aku benar."),
};

const int JUMLAH_AKSI_AKAR = (int)(sizeof AKSI_AKAR / sizeof AKSI_AKAR[0]);
