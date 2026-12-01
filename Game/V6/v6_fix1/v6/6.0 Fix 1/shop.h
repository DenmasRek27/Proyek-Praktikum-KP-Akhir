#ifndef SHOP_H
#define SHOP_H
#include "player.h"

extern int g_diskonKeliling;            /* % diskon pedagang keliling (0 di pasar biasa) */
int hargaToko(const Player *p, int dasar);
void bukaToko(Player *p);
void bukaPandaiBesi(Player *p);
#endif
