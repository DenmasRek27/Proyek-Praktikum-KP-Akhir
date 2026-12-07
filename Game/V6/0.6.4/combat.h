#ifndef COMBAT_H
#define COMBAT_H
#include "player.h"

void mulaiEncounter(Player *p);                 /* encounter acak di tempat acak */
void mulaiEncounterDi(Player *p, int bg);       /* musuh/pedagang menyesuaikan latar (BG_*) */
void mulaiPemburuHadiah(Player *p);             /* karma buruk */
int mulaiEncounterTambang(Player *p, int tingkat); /* 1 = sedang, 2 = tinggi; return 1 bila musuh dikalahkan dan pemain selamat */
void mulaiBoss(Player *p, int tingkat);         /* 0..2 + 3 = Duskit */
#endif
