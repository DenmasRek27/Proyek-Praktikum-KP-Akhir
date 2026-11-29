# Syntax Odyssey - Version 5 Fix 1

## Cara build
**Windows (jendela buku):** pasang MinGW-w64, lalu jalankan `build.bat` (atau `make`) -> `kisah.exe`.
**Versi teks (semua OS, mesin yang sama):** `make konsol` -> `./konsol`.
**Bot uji tanpa layar:** `make sim` -> `./sim 1000` (opsional: `./sim 1000 3` = bot memburu jalur 3).

## Kontrol (jendela)
Klik kartu untuk memilih. Klik teks untuk melewati animasi ketik.
Membaca ulang buku: panah kiri/kanan, PgUp/PgDn, roda mouse, atau klik tepi halaman.

## Susunan berkas
| Berkas | Isi |
|---|---|
| `game.c/.h` | Mesin: hari, hub, simpul, combat, toko, bengkel, ramuan, akhir tahun, ending |
| `book.c` | UI Win32 GDI: buku, pagination, kartu, animasi |
| `konsol.c`, `sim.c` | Antarmuka teks dan bot uji |
| `aksi*.c/.h` | Pohon aksi: umum, 6 jalur (Pedang, Akar, Kertas, Kantong, Langkah, Lentera), acak/sub |
| `player`, `jalur`, `outcome`, `journal`, `ending`, `util` | Inti |

## Cara kerja inti
- **Hub Hari Aksi** (hari 1-3): semua aksi yang memenuhi syarat muncul, diurutkan acak berbobot; poin jalur dan jalur dominan menggeser kartu ke halaman depan. Kegiatan kanak-kanak makin jarang muncul seiring umur.
- **Simpul** (`M_CERITA`): membuka daftar anak, tanpa energi. Aksi biasa yang punya anak membuka anaknya setelah hasilnya keluar.
- **Hari Acak** (hari 4-5): satu pembuka `INDUK_ACAK` dipilih acak. Pembuka bertanda flag hanya muncul bagi yang menempuh jalur itu.
- **Sub-kejadian**: kolom `sub` (%) sebuah aksi memicu pembuka `INDUK_SUB`.
- **Tingkat jalur 1-3**: baris milestone memberi flag `FLG_<JALUR>1..3` dan perk: Pedang +3 damage/tingkat, Akar ramuan +5 dan pulih lebih cepat, Kertas +2 bonus dadu, Kantong diskon 1 g dan negosiasi, Langkah kabur +15% dan kebal penalti cuaca, Lentera +3 karma dan Mental pulih tiap tahun.
- **Ending**: gagal (Kesehatan/Mental/emas 0); di umur 106: bertema jalur (poin dominan >= 36, Kesehatan dan Mental >= 30), Komunitas, Mandiri, atau Bertahan.
- Seluruh hidup tercatat di `Journal` (128 KB; pemakaian terukur maks ~82 KB).
- Aksi gratis (energi 0) hanya bisa dipakai sekali sehari agar tidak bisa di-farm.

## Perubahan terhadap berkas yang Anda kirim
- `aksi.h`: include diperbaiki (tanpa `../core/`), tambah `INDUK_SUB`, `FLG_PENGEMBARA`; `JUMLAH_BAGIAN_AKSI` dihapus (registry menghitung otomatis).
- `aksi_makro.h`: tambah `AKZ`, `AKM` dan penyingkat efek `FX1/FX2/FXN/BD1/BD2` untuk baris bersyarat flag.
- `aksi_umum.c`: baris 31, 32, 43 memakai `AKM/AKZ` (sub-kejadian, syarat luka, cuaca); baris 65 baru (merawat luka).
- `player`: tambah `clearFlag`, `NAMA_BAHAN`. `util.h`: deklarasi UI-only yang tak pernah didefinisikan dibuang.
- `journal.h`: `JURNAL_MAKS` 128 KB. `ending`: ditulis ulang (ending bertema jalur).
- Angka bos diturunkan: HP 60/100/150, serangan 5/7/10 (versi lama 70/130/200 dan 6/9/13 membuat hampir semua tewas tanpa perlengkapan).

## Status pengujian
- Mesin: 2000+ kehidupan acak lewat bot, dengan AddressSanitizer dan UBSan, tanpa macet, crash, atau buku penuh. Bot yang belanja dan merakit mencapai umur 106 di ~90% permainan; bot acak biasanya tewas di bos umur 46.
- Keenam ending bertema terbukti bisa dicapai.
- **`book.c` belum pernah dijalankan.** Lingkungan saya tak punya Windows/MinGW; saya hanya memeriksa sintaksnya terhadap deklarasi Win32. Kerangkanya dari `diary.c` Anda, tapi pagination dan baca-ulang adalah kode baru. Bila ada galat saat build atau teks terpotong, kirimkan pesannya.
