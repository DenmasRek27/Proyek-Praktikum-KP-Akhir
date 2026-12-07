#ifndef UTIL_H
#define UTIL_H

#include "gfx.h"   /* hook presentasi; di build GFX juga mengalihkan printf */

int acak(int min, int max);
int batasi(int v, int lo, int hi);
int peluang(int persen);
int bacaAngka(int min, int max);
/* Seperti bacaAngka, tapi di konsol "?N" mencetak info(N) (pratinjau pohon aksi). Di GFX: tombol D. */
int bacaPilihanInfo(int min, int max, const char *(*info)(int));
void tungguEnter(void);
void bersihkanLayar(void);

#endif
