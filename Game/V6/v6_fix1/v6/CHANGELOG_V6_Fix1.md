# Syntax Odyssey V6 Fix 1 (base V3 + engine V5.2)

Build: `make console` (teks) | `make sim` (bot uji, tanpa raylib) | `make gfx` (butuh raylib).
`./sim 500` memainkan 500 kehidupan dengan mesin yang sama persis dengan build grafis.

## Dari V3 (dipertahankan)
Siklus tahun (3 Hari Aksi, 2 Hari Acak, boss 16/46/86, Duskit di 106), jembatan raylib, toko, pandai besi, 4 boss.

## Dari V5.2 (disuntikkan)
Pohon aksi data-driven (aksi_*.c), 6 Jalur + tingkat, cuaca, sub-kejadian, dadu 5 tingkat, 5 ramuan, 12 ending.

## Baru di V6
- Jurus spesial pemain (submenu Serang): Tebasan Penembus, Perisai Baja, Taruhan Takdir (perlengkapan); Tebasan Pemburu, Tusukan Beracun, Sihir Penyerap (Jalur tingkat 1). Ada cooldown, racun/berdarah.
- Jurus boss: Alfa (Lolongan), Kepala Bandit (Pasir & Rampas), Naga (Napas Api + terbakar, fase 2), Duskit (Lubang Hitam + pasif Zirah Terkutuk).
- Pedagang keliling: Buka toko / Bunuh dan jarah (lawan sungguhan, Karma -15) / Tinggalkan.
- Karma: >=25 diskon 15% + warga menolong + kejadian berkah; <=-20 harga +25%, Pemburu Hadiah; <=-25 pedagang menolak; <=-40 kejadian gelap + ending Buronan.
- Racik herbal (1 energi, ramuan acak). Pratinjau pohon aksi: D di GUI, `?N` di konsol. Tahan W/S/A/D = ulang otomatis.
- Musuh menyesuaikan lokasi aksi; encounter dari aksi berisiko lebih sering saat gagal.
- Perbaikan: emas pas bisa dibelanjakan; emas 0 = kelaparan (Kes -6, Men -3 per hari), ending Miskin dihapus.
- Kesulitan: stat awal 60/55/18/15, biaya hidup 3/6/9 menurut umur, pemulihan tahunan 5, musuh biasa naik seiring umur.

## Belum / catatan
- Konsol memakai input baris (belum _getch). Event GFX_EV_TREE_TOGGLE tidak dibuat (tanpa suara khusus).
- Build raylib hanya dicek sintaks (stub header) + uji jembatan berthread; belum dijalankan dengan jendela.
- Bot uji naif: ~4% hidup sampai ending; tembok utama Naga (umur 86). Konstanta ada di combat.c.
