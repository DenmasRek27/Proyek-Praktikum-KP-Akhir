#ifndef ACTION_H
#define ACTION_H
#include "player.h"

void aksiMulai(void);                  /* reset cache pohon aksi (awal permainan) */
void aksiHariBaru(void);               /* aksi gratis boleh dipakai lagi */
int jalankanAksiKerja(Player *p);      /* satu langkah hub Hari Aksi. 1 bila pemain mengakhiri hari */
void jalankanHariAcak(Player *p);      /* satu Hari Acak penuh (pembuka acak -> pohon pilihan) */
#endif
