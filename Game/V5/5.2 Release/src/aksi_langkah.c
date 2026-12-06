#include "aksi.h"
#include "aksi_makro.h"

/* Jalur Langkah: jalan setapak -> pengantar kabar -> penjelajah. (FLG_LANGKAH1..3) */

const AksiCerita AKSI_LANGKAH[] = {
 AKC(500, INDUK_PAGI, JALUR_LANGKAH, 11, VIBE_WASPADA, LATAR_PERBATASAN,
     "mengikuti jalan setapak ke arah perbatasan.",
     "Jalannya makin sempit, makin sepi. Dari sini, desa hanya tampak seperti kepulan asap."),
 AK1(501, 500, JALUR_LANGKAH, 11, 1, VIBE_TENANG, LATAR_PERBATASAN, STAT_KESEHATAN, 2, 5,
     "berjalan jauh tanpa berhenti sampai matahari tinggi.",
     "Betisku panas, napasku teratur. Entah kenapa aku merasa lebih ringan."),
 AK1(502, 500, JALUR_LANGKAH, 11, 1, VIBE_WASPADA, LATAR_PERBATASAN, STAT_MENTAL, 3, 6,
     "menghafal tikungan dan penanda jalan sepanjang tepi hutan.",
     "Batu berlumut berarti utara. Pohon bengkok berarti air. Aku menyimpan semuanya di kepala."),
 AKM(503, 500, JALUR_LANGKAH, 4, 11, 2, M_PASTI, VIBE_WASPADA, LATAR_PERBATASAN, 0, 0, 0, L_NONE,
     -1, FLG_LANGKAH1, FLG_LANGKAH1,
     FX2(STAT_KESEHATAN, 3, 3, STAT_MENTAL, 3, 3), FXN,
     "bergabung dengan seorang pengantar surat yang sedang beristirahat.",
     "Ia mengajariku mengatur napas dan langkah: tiga hirup, tiga hembus, jangan pernah berlari."),

 AKM(504, INDUK_PAGI, JALUR_LANGKAH, 0, 16, 0, M_CERITA, VIBE_WASPADA, LATAR_PERBATASAN, 0, 0, 0, L_NONE,
     FLG_LANGKAH1, -1, -1, FXN, FXN,
     "melangkah melewati batas yang belum pernah kutempuh.",
     "Tanda-tanda jalan berhenti di sini. Selebihnya hanya tanah yang belum dinamai."),
 AKE(505, 504, JALUR_LANGKAH, 16, 2, VIBE_WASPADA, LATAR_PERBATASAN, 30, STAT_KEKAYAAN, 5, 11,
     "mengantar kabar dan paket kecil antar desa.",
     "Upahnya tidak besar, tapi setiap desa yang kulewati menambah satu nama dalam ingatanku."),
 AKR(506, 504, JALUR_LANGKAH, 16, 2, VIBE_WASPADA, LATAR_BAHAYA,
     STAT_KEKAYAAN, 6, 12, STAT_MENTAL, 2, 4, STAT_KESEHATAN, -6, STAT_MENTAL, -3,
     "menempuh jalan pintas melewati lembah yang curam.",
     "Tanahnya longsor di bawah kakiku dua kali. Aku mencengkeram akar dan terus maju."),
 AKM(507, 504, JALUR_LANGKAH, 5, 16, 2, M_RISIKO, VIBE_WASPADA, LATAR_PERBATASAN, 0, 0, 0, L_NONE,
     FLG_LANGKAH1, FLG_LANGKAH2, FLG_LANGKAH2,
     FX2(STAT_REPUTASI, 5, 9, STAT_MENTAL, 3, 5), BD2(STAT_KESEHATAN, -6, STAT_MENTAL, -4),
     "memimpin rombongan kecil melintasi jalan yang berkabut tebal.",
     "Aku berjalan paling depan dan menghitung langkah keras-keras supaya mereka tidak panik."),

 AKM(508, INDUK_PAGI, JALUR_LANGKAH, 0, 46, 0, M_CERITA, VIBE_WASPADA, LATAR_PUNCAK, 0, 0, 0, L_NONE,
     FLG_LANGKAH2, -1, -1, FXN, FXN,
     "menyusuri jalur-jalur tua yang tak tercatat di peta mana pun.",
     "Sebagian jalurnya hanya muncul saat kabut menipis. Aku mencatatnya satu per satu."),
 AK2(509, 508, JALUR_LANGKAH, 46, 1, VIBE_BERKAH, LATAR_DESA, STAT_MENTAL, 4, 8, STAT_REPUTASI, 2, 4,
     "menggambar peta jalur baru untuk para kafilah.",
     "Garis demi garis, tikungan demi tikungan. Orang akan melewatinya lama setelah aku pergi."),
 AKE(510, 508, JALUR_LANGKAH, 46, 2, VIBE_WASPADA, LATAR_PUNCAK, 35, STAT_KEKAYAAN, 7, 14,
     "membuka rute dagang baru melintasi pegunungan.",
     "Aku memasang tanda di setiap persimpangan. Anginnya menusuk, tapi pemandangannya tak ternilai."),
 AKM(511, 508, JALUR_LANGKAH, 6, 46, 2, M_RISIKO, VIBE_WASPADA, LATAR_PUNCAK, 0, 0, 0, L_NONE,
     FLG_LANGKAH2, FLG_LANGKAH3, FLG_LANGKAH3,
     FX2(STAT_REPUTASI, 8, 12, STAT_MENTAL, 4, 8), BD2(STAT_KESEHATAN, -9, STAT_MENTAL, -4),
     "mendaki puncak yang belum pernah didaki siapa pun dari desa.",
     "Di puncak, desa hanya seujung kuku. Aku berdiri lama dan tidak mengatakan apa-apa."),
};

const int JUMLAH_AKSI_LANGKAH = (int)(sizeof AKSI_LANGKAH / sizeof AKSI_LANGKAH[0]);
