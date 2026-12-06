#ifndef UTIL_H
#define UTIL_H

#include "gfx/gfx.h"   /* hook presentasi; di build GFX juga mengalihkan printf */

/* Hasil parseAngka */
enum { PARSE_OK = 0, PARSE_NULL, PARSE_KOSONG, PARSE_BUKAN_ANGKA, PARSE_DI_LUAR_RENTANG };

int acak(int min, int max);
int batasi(int v, int lo, int hi);
int peluang(int persen);                              /* 0/100 tidak memakai RNG */
int salinTeks(char *dst, int kapasitas, const char *src);
int tambahTeks(char *dst, int kapasitas, const char *src);
int tambahJenuh(int a, int b);                        /* a+b tanpa overflow int (dijenuhkan) */
int parseAngka(const char *s, int lo, int hi, int *out);
const char *pesanParse(int kode);
int bacaAngka(int min, int max);
void tungguEnter(void);
void bersihkanLayar(void);

#endif
