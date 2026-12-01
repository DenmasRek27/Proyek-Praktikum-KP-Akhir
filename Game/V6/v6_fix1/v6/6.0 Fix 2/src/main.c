#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"
#include "util.h"

#ifdef GFX
extern int gfx_run(void);
void gfx_game_entry(void) {
    const char *seed = getenv("KP_SEED");
    srand(seed ? (unsigned)atoi(seed) : (unsigned)time(NULL));
    jalankanGame();
    gfx_attach(NULL);
    tungguEnter();
}
int main(void) {
    return gfx_run();
}
#else
int main(void) {
    fprintf(stderr, "1. Memulai main...\n");
    fflush(stdout);

    srand((unsigned)time(NULL));
    
    fprintf(stderr, "2. Mencoba inisialisasi player...\n");
    fflush(stdout);
    
    Player p;
    inisialisasiPlayer(&p);
    fprintf(stderr, "3. Player terinisialisasi.\n");
    fflush(stdout);

    fprintf(stderr, "4. Memuat aksi...\n");
    fflush(stdout);
    
    aksiMulai();
    fprintf(stderr, "5. Aksi termuat. Masuk ke game loop...\n");
    fflush(stdout);

    // Jalankan game asli sekarang
    jalankanGame();

    fprintf(stderr, "Game berakhir normal.\n");
    system("pause");
    return 0;
}
#endif
