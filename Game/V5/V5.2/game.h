#ifndef V5_GAME_H
#define V5_GAME_H

/* Mesin permainan: tidak tahu apa-apa soal layar. UI cukup membaca `jr` (buku),
 * `opts` (kartu pilihan) dan status di bawah, lalu memanggil gamePilih(). */

#include "player.h"
#include "journal.h"
#include "ending.h"
#include "aksi.h"

#define MAXOPT 96

typedef struct {
    char label[160];     /* kalimat di kartu (huruf kecil di awal; UI yang mengkapitalkan) */
    int vibe;            /* VIBE_* untuk coretan kartu */
    int kind, arg;       /* internal */
} Opt;

extern Player pl;
extern Journal jr;
extern Opt opts[MAXOPT];
extern int nopt;
extern int hari;         /* 1..3 Hari Aksi, 4..5 Hari Acak, 6 = akhir tahun */
extern int cuaca;        /* CUACA_* */
extern int bg;           /* BG_* latar saat ini */
extern Ending hasil;     /* ENDING_NONE selama permainan berjalan */

void gameMulai(unsigned seed);     /* siapkan permainan baru */
void gameAwal(void);               /* tulis prolog dan siapkan kartu pertama */
void gamePilih(int i);             /* jalankan kartu opts[i] */
int gameSelesai(void);
const char *namaCuaca(int c);

#endif
