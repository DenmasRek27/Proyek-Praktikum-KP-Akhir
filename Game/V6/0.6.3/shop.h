#ifndef SHOP_H
#define SHOP_H
#include "player.h"

#define DISKON_PEDAGANG_PCT 30
extern int g_diskonKeliling;            /* % diskon pedagang keliling (0 di pasar biasa) */
int hargaToko(const Player *p, int dasar);
int diskonJalur(const Player *p);       /* % diskon dari jalur Kantong + Kawan Pasar (maks 20) */
int diskonTotal(const Player *p);       /* % total (maks 60) */
int kenaikanHarga(const Player *p);     /* % kenaikan dari karma buruk + cuaca */
void bukaToko(Player *p);
void bukaPandaiBesi(Player *p);
#endif
