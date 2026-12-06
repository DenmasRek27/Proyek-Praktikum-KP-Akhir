# Syntax Odyssey 0.6.1 Dev

Dibangun di atas **V6 Fix 1** (satu-satunya sumber V6 yang tersedia saat pembangunan). Perubahan sengaja terisolasi supaya
bisa digabung ke Fix 3: bandingkan berkas yang disebut di bawah, jangan menimpa seluruh folder.
Rencana: `PLAN_0.6.1.md`.

## Baru / berubah
**Karma (-50..+50)**: >+40 diskon toko 30% | >+30 kejadian berkah (baru: id 816-818) | >+15 warga menolong |
<=-20 harga +25% dan Pemburu Hadiah | <=-25 pedagang menolak | <=-35 kejadian gelap + **tanda Buronan permanen** (ending Buronan
tetap berlaku walau karma kemudian naik). Angka ada di `player.h`.

**Harga (satu rumus, `shop.c`)**: harga = dasar x (1 + kenaikan) x (1 - diskon). Diskon dijumlah: karma 30% + jalur maks 20%
(Kantong 5%/tingkat + Kawan Pasar 5%) = tepat 50%; pedagang keliling 30%; batas total 60%. Kenaikan: karma buruk +25%, cuaca -5..+10%.
Berlaku juga di pandai besi. Membership tetap 40.

**Tas ramuan**: maks 10 gabungan; **Tas Besar** (60 g, sekali beli) menjadi 25. Ada menu **Buang ramuan** di tas (di luar combat)
agar tas penuh jenis yang salah tidak mengunci pemain.

**Pedagang keliling**: 20% dari pertemuan (musuh 80%), menjual katalog toko diskon 30%, tetap bisa dirampok atau ditinggalkan.

**Cuaca**: selain dadu, kini memengaruhi harga, keramahan warga (bonus Reputasi aksi, peluang ditolong), dan peluang kejadian
buruk/baik (encounter dari aksi berisiko, Pemburu Hadiah, pertemuan di hari acak, bobot kejadian berkah/gelap).

**Kekurangan jalur (mulai tingkat 2)**: Pedang -1 Mental/tahun | Akar -1 damage | Kertas -1 pemulihan tahunan |
Kantong -1 keramahan warga (tingkat 3) | Langkah +1 biaya hidup | Lentera -1 damage.

**Cerita**: kejadian Hari Acak bertanda jalur makin sering muncul seiring poin jalur (bobot = 1 + poin/3, +2 jalur dominan).

**Jurnal Perjalanan** (J atau menu Jeda), dipindahkan dari 1.0.0-alpha.1 (`journal.c/h`, `journal_ui.c`, `chronicle.c/h`).
**Perbaikan bug menu Jeda**: Enter pada "Jurnal" membuka lalu menutup jurnal di frame yang sama (dua suara, kembali ke game),
dan Enter pada "Lanjutkan" bocor ke menu game. Perbaikan: `in = none;` di akhir blok jeda (`render.c`).

**Audio**: volume selalu 100%; tombol M, -, = dan toast volume dihapus.
**Lain-lain**: typo judul "ODYSSES" -> "ODYSSEY"; `version.h` ditambahkan (hilang di zip Fix 1); Makefile ditambahkan;
judul jendela memakai versi.

## Pengujian (semua dijalankan; raylib NYATA belum)
- `tests/test_061.c`: 40 pengecekan (harga 50%/60%, ambang karma "lebih dari", tanda permanen, tas, cuaca, denda jalur). 40/40 lulus;
  uji mutasi (ambang diubah) memang gagal.
- `./sim 1000`: 0 macet. ASan+UBSan 300 hidup: bersih. Jurnal tidak menggeser RNG (hasil sim identik sebelum/sesudah jurnal).
- Berkas raylib (render, scene_ui, journal_ui, audio, bridge) hanya diperiksa sintaks dengan header stub; belum dijalankan.

**Keseimbangan (bot naif, 1000 hidup, seed sama)**: sampai ending: Fix 1 = 34, 0.6.1 = 8. Mati di umur 86 (Naga): 668 -> 744.
Penyebab utama (diukur dengan mematikan satu per satu): batas tas ramuan. Dengan batas 25 hasilnya hampir sama dengan tanpa batas,
jadi **Tas Besar adalah pembelian kunci**. Ini sesuai keinginan "lebih menantang", tapi angka (batas 10, harga tas 60) perlu uji main nyata.

## Belum dikerjakan (sesuai rencana: perlu persetujuan dulu)
- Perluasan cerita dan sub-kejadian (A11/A12): menunggu garis besar yang kamu setujui.
- Efek ramuan yang diperluas (A27): menunggu nilai yang kamu setujui.
- Audit A13 (satu aksi = satu sifat) belum dilakukan menyeluruh.
- Diurus ke 0.6.2+: tempat belajar jurus, jurus baru, landmark "Pergi ke...".

## Catatan
- Konsol memakai input baris. Jurnal hanya terlihat di GUI.
- Poin cuaca/denda jalur/harga tas adalah nilai awal (`TUNE`), mudah diubah di `player.c` / `player.h`.
