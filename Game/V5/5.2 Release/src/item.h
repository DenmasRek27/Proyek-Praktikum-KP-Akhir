#ifndef SO_ITEM_H
#define SO_ITEM_H

/* Pemakaian ramuan. SATU pintu: inventory hanya berkurang bila pemakaian berhasil
 * dan ada efek nyata pada kondisi pemain. Tidak tahu apa pun soal layar/jurnal. */

#include "player.h"

#define RAMUAN_HEAL_DASAR   20      /* + RAMUAN_HEAL_PER_AKAR per tingkat Jalur Akar */
#define RAMUAN_HEAL_PER_AKAR 5
#define RAMUAN_SEGAR_ENERGI 2
#define RAMUAN_TENANG_MENTAL 20
#define RAMUAN_KARMA_BUFF   20      /* nilai Kisah (V5.3 memakai 10) */

typedef enum {
    PAKAI_OK,
    PAKAI_TIDAK_VALID,        /* indeks ramuan / pointer salah */
    PAKAI_KEHABISAN,          /* stok 0 */
    PAKAI_PENUH,              /* statistik terkait sudah penuh: tidak ada efek */
    PAKAI_SUDAH_AKTIF,        /* buff yang sama masih berjalan */
    PAKAI_KONTEKS,            /* ramuan ini tidak dipakai di situasi sekarang */
    PAKAI_GAME_OVER           /* karakter sudah tamat */
} PakaiHasil;

/* combat: 1 bila dipakai di tengah pertarungan. tierAkar: 0..3. gameOver: 1 bila tamat.
 * *efek (boleh NULL) diisi jumlah pemulihan nyata (HP/energi/mental) bila PAKAI_OK. */
PakaiHasil itemPakai(Player *p, int idx, int combat, int tierAkar, int gameOver, int *efek);

/* Kalimat untuk jurnal. Untuk PAKAI_OK mengembalikan narasi efek (pakai efek dari itemPakai). */
const char *pesanPakai(PakaiHasil h, int idx);

/* Apakah ramuan idx masuk daftar tas pada konteks ini (punya stok dan jenis yang relevan). */
int ramuanTampil(const Player *p, int idx, int combat);

#endif
