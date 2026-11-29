#ifndef UTIL_H
#define UTIL_H

int acak(int min, int max);
int batasi(int v, int lo, int hi);
int peluang(int persen);
int salinTeks(char *dst, int kapasitas, const char *src);
int tambahTeks(char *dst, int kapasitas, const char *src);

/* shortcut: UI-only, belum ada definisinya di util.c; tambahkan saat UI dibuat */
int bacaAngka(int min, int max);
void tungguEnter(void);
void bersihkanLayar(void);

#endif
