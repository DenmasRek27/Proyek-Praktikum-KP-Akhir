#ifndef COMBAT_H
#define COMBAT_H
#include "player.h"

void mulaiEncounter(Player *p);                 /* encounter acak di tempat acak */
void mulaiEncounterDi(Player *p, int bg);       /* musuh/pedagang menyesuaikan latar (BG_*) */
void mulaiPemburuHadiah(Player *p);             /* karma buruk */
void mulaiBoss(Player *p, int tingkat);         /* 0..2 + 3 = Duskit */
#endif
