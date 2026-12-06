#include "aksi.h"
#include "aksi_makro.h"

/* Jalur Kantong: pedagang tua -> lapak sendiri -> gudang dan kafilah. (FLG_KANTONG1..3) */

const AksiCerita AKSI_KANTONG[] = {
 AKC(400, INDUK_PAGI, JALUR_KANTONG, 11, VIBE_KERJA, LATAR_PASAR,
     "menemani seorang pedagang tua menghitung dagangannya di pasar.",
     "Jarinya bergerak di atas koin lebih cepat dari mataku. Ia tidak berhenti bicara sambil menghitung."),
 AK1(401, 400, JALUR_KANTONG, 11, 1, VIBE_KERJA, LATAR_PASAR, STAT_KEKAYAAN, 3, 7,
     "menimbang ulang barang dan memeriksa timbangannya.",
     "Timbangan yang curang berat sebelah. Aku belajar merasakannya lewat telapak tangan."),
 AK2(402, 400, JALUR_KANTONG, 11, 1, VIBE_TENANG, LATAR_PASAR, STAT_REPUTASI, 3, 6, STAT_KEKAYAAN, 1, 4,
     "menawarkan dagangan dengan senyum paling meyakinkan.",
     "Seorang ibu membeli lebih banyak dari yang ia rencanakan. Aku tidak merasa bersalah."),
 AKM(403, 400, JALUR_KANTONG, 4, 11, 2, M_PASTI, VIBE_KERJA, LATAR_PASAR, 0, 0, 0, L_NONE,
     -1, FLG_KANTONG1, FLG_KANTONG1,
     FX2(STAT_KEKAYAAN, 4, 4, STAT_MENTAL, 2, 2), FXN,
     "meminta pedagang tua itu mengajariku cara menawar.",
     "Aturan pertamanya: jangan pernah menyebut harga duluan. Aturan keduanya: jangan lupa aturan pertama."),

 AKM(404, INDUK_PAGI, JALUR_KANTONG, 0, 16, 0, M_CERITA, VIBE_KERJA, LATAR_PASAR, 0, 0, 0, L_NONE,
     FLG_KANTONG1, -1, -1, FXN, FXN,
     "membuka lapak kecilku sendiri di sudut pasar.",
     "Lapaknya hanya dua papan di atas tong. Tapi plangnya kutulis dengan namaku."),
 AK2(405, 404, JALUR_KANTONG, 16, 1, VIBE_KERJA, LATAR_PASAR, STAT_KEKAYAAN, 5, 11, STAT_REPUTASI, 1, 3,
     "menjajakan barang dari satu desa ke desa lain.",
     "Aku membeli murah di hulu dan menjual mahal di hilir. Sederhana, selama jalan masih terbuka."),
 AKR(406, 404, JALUR_KANTONG, 16, 2, VIBE_WASPADA, LATAR_PASAR,
     STAT_KEKAYAAN, 8, 16, STAT_REPUTASI, 2, 4, STAT_KEKAYAAN, -5, STAT_REPUTASI, -3,
     "menanam seluruh modal pada barang langka dari kafilah asing.",
     "Barangnya aneh, harganya lebih aneh. Aku menghitung dua kali dan tetap tidak yakin."),
 AKM(407, 404, JALUR_KANTONG, 5, 16, 2, M_RISIKO, VIBE_KERJA, LATAR_PASAR, 0, 0, 0, L_NONE,
     FLG_KANTONG1, FLG_KANTONG2, FLG_KANTONG2,
     FX2(STAT_REPUTASI, 5, 9, STAT_KEKAYAAN, 6, 10), BD2(STAT_REPUTASI, -4, STAT_KEKAYAAN, -4),
     "menengahi kesepakatan besar dua pedagang yang berselisih.",
     "Keduanya sama-sama merasa dirugikan. Tugasku membuat mereka merasa sama-sama menang."),

 AKM(408, INDUK_PAGI, JALUR_KANTONG, 0, 46, 0, M_CERITA, VIBE_KERJA, LATAR_PASAR, 0, 0, 0, L_NONE,
     FLG_KANTONG2, -1, -1, FXN, FXN,
     "mengunjungi gudang dan rombongan kafilahku.",
     "Karung dan peti bertumpuk sampai langit-langit. Bau rempah menempel sampai ke rambutku."),
 AK2(409, 408, JALUR_KANTONG, 46, 1, VIBE_KERJA, LATAR_PASAR, STAT_KEKAYAAN, 7, 14, STAT_MENTAL, -1, -1,
     "memeriksa pembukuan gudang dan kiriman yang masuk.",
     "Angka-angka rapi menenangkan, tapi satu baris yang meleset bisa membuatku terjaga semalaman."),
 AKE(410, 408, JALUR_KANTONG, 46, 2, VIBE_WASPADA, LATAR_PERBATASAN, 25, STAT_KEKAYAAN, 6, 12,
     "mengawal kiriman berharga menuju kota seberang.",
     "Roda gerobak berderit sepanjang jalan. Aku mengawasi setiap bayangan di pinggir jalur."),
 AKM(411, 408, JALUR_KANTONG, 6, 46, 2, M_RISIKO, VIBE_KERJA, LATAR_PASAR, 0, 0, 0, L_NONE,
     FLG_KANTONG2, FLG_KANTONG3, FLG_KANTONG3,
     FX2(STAT_KEKAYAAN, 10, 18, STAT_REPUTASI, 4, 8), BD2(STAT_KEKAYAAN, -8, STAT_REPUTASI, -4),
     "menawar sewa seluruh deretan kios pasar untuk desa.",
     "Aku duduk di seberang meja kepala pasar dan menyadari tanganku tidak gemetar lagi."),
};

const int JUMLAH_AKSI_KANTONG = (int)(sizeof AKSI_KANTONG / sizeof AKSI_KANTONG[0]);
