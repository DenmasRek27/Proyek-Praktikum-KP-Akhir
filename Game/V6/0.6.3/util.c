#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "util.h"

int acak(int min, int max) {
    if (max <= min) return min;
    return min + rand() % (max - min + 1);
}
int batasi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
int peluang(int persen) {
    if (persen <= 0) return 0;
    if (persen >= 100) return 1;
    return acak(1, 100) <= persen;
}

#ifdef GFX
int bacaAngka(int min, int max) { return gx_pilih(min, max); }
int bacaPilihanInfo(int min, int max, const char *(*info)(int)) { (void)info; return gx_pilih(min, max); }
void tungguEnter(void)          { gx_lanjut(); }
void bersihkanLayar(void)       { gx_bersih(); }
#else
int bacaPilihanInfo(int min, int max, const char *(*info)(int)) {
    char buf[64];
    int n;
    while (1) {
        printf("> ");
        if (fgets(buf, sizeof(buf), stdin) == NULL) exit(0);
        if (buf[0] == '?' || tolower((unsigned char)buf[0]) == 'd') {
            if (info && sscanf(buf + 1, "%d", &n) == 1 && n >= min && n <= max)
                printf("   [Cabang] %s\n", info(n)[0] ? info(n) : "(tidak ada)");
            else printf("Ketik ?N untuk melihat cabang pilihan N.\n");
            continue;
        }
        if (sscanf(buf, "%d", &n) == 1 && n >= min && n <= max) return n;
        printf("Masukkan angka %d-%d.\n", min, max);
    }
}
int bacaAngka(int min, int max) { return bacaPilihanInfo(min, max, NULL); }
void tungguEnter(void) {
    char buf[32];
    printf("\n[Tekan Enter untuk lanjut...]");
    if (fgets(buf, sizeof(buf), stdin) == NULL) exit(0);
}
void bersihkanLayar(void) {
#ifdef _WIN32
    if (system("cls")) {}
#else
    if (system("clear")) {}
#endif
}
#endif
