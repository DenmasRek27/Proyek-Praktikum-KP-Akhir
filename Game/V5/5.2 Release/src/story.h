#ifndef SO_STORY_H
#define SO_STORY_H
/* Adapter mesin cerita V5.3 -> arsitektur blocking Kisah.
 * Seluruh pilihan tampil lewat bacaAngka (jembatan -> UI raylib). Tidak ada UI di sini.
 * Satu Player, satu dadu (tentukanOutcome), satu sistem energi: milik Kisah. */
#include "player.h"
#include "journal.h"
#include "flags.h"
#include "aksi.h"

extern Journal jr;                          /* riwayat permanen sesi (dibaca penampil jurnal) */

void storyMulai(Player *p);                 /* game baru: reset registry, hari, jurnal */
void storySelesai(void);                    /* bebaskan memori jurnal (akhir program) */
void storyHariBaru(Player *p, int hariAksi, int hari);   /* cuaca, flag otomatis, catatan hari */
void storyLaporHari(const Player *p);       /* cetak cuaca hari ini ke layar */
int  storyHubTersedia(const Player *p);     /* ada kartu cerita yang bisa dipilih sekarang? */
int  storyHub(Player *p);                   /* 1 = satu aksi cerita selesai, 0 = kembali tanpa aksi */
int  storyHariAcak(Player *p);              /* 1 = kejadian acak registry dijalankan */
int  storyBonusUmum(const Player *p);       /* cuaca + Kertas: bonus dadu */
int  storyHarga(const Player *p, int dasar);/* harga toko setelah Kantong + Kawan Pasar */
int  storyPulihTahunan(const Player *p);    /* bonus pemulihan akhir tahun (Akar, Kawan Desa) */
int  storyMentalTahunan(const Player *p);   /* bonus mental akhir tahun (Lentera) */
void storyBossKalah(Player *p, int tingkat);/* flag boss + catatan */
void storyCatat(const char *fmt, ...);      /* tambah paragraf ke jurnal (dan bukan ke layar) */
void storyEnding(const Player *p, int ending);          /* tulis penutup ke jurnal */
int  storyCuaca(void);
const char *storyNamaCuaca(int c);
int  storyJumlahSekali(void);               /* statistik uji */
int  storyCakupan(unsigned char *ada, int kapasitas);   /* uji: aksi mana yang pernah dijalankan */
void storyCakupanReset(void);
const AksiCerita *storyAksiKe(int i);                  /* uji: baris registry ke-i */

#define KAWAN_PASAR_DISKON 1
#define KAWAN_DESA_PULIH   2
#define KAWAN_HUTAN_KABUR  10
#endif
