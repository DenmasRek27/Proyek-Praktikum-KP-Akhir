#ifndef GFX_H
#define GFX_H
/*
 * Hook presentasi untuk logika game.
 * - Build konsol (tanpa -DGFX): seluruh hook menjadi no-op, game tetap identik dengan aslinya.
 * - Build grafis (-DGFX): printf dialihkan ke jembatan (gfx_bridge.c) dan hook menyampaikan
 *   KEJADIAN (read-only) ke frontend. Hook TIDAK pernah mengubah state atau RNG game.
 */
#include "gfx_defs.h"

/* Hook uji: KP_DEBUG_AGE / KP_DEBUG_POTION / KP_DEBUG_GEAR mengatur kondisi awal. Hanya ada bila -DGFX_DEBUG. */
#ifdef GFX_DEBUG
#include <stdlib.h>
#include "player.h"
static inline void gfx_debug_apply(Player *p) {
    const char *a = getenv("KP_DEBUG_AGE"), *h = getenv("KP_DEBUG_POTION"), *g = getenv("KP_DEBUG_GEAR");
    int i;
    if (!a) return;
    p->umur = atoi(a);
    for (i = 0; i < JUMLAH_STAT; i++) p->stat[i] = 80;
    p->ramuan[0] = h ? atoi(h) : 2; p->ramuan[1] = 1; p->ramuan[2] = 1;
    p->levelEq[EQ_PEDANG] = g ? atoi(g) : 2; p->levelEq[EQ_ZIRAH] = g ? atoi(g) : 1;
}
#define gfx_debug_setup(p) gfx_debug_apply(p)
#else
#define gfx_debug_setup(p) ((void)0)
#endif

#ifdef GFX
#include "player.h"

void gfx_attach(const Player *p);
void gfx_scene_set(int scene);
void gfx_push(int scene);
void gfx_pop(void);
void gfx_battle_begin(const char *nama, int jenis, int tingkat, int hp);
void gfx_battle_status(int kondisi);
void gfx_battle_end(void);
void gfx_event(int type, int a, int b);
void gfx_ending(int ending);
void gfx_combat_state(int mask, int enemyHp);   /* status combat + HP musuh (tanpa animasi) */
void gfx_opt_info(int n, const char *info);     /* teks pratinjau pohon aksi untuk opsi n (tombol D) */
void gfx_journal_sync(const char *teks, int panjang);   /* cermin jurnal untuk penampil di UI (read-only) */

int  gx_printf(const char *fmt, ...);
int  gx_pilih(int min, int max);
void gx_lanjut(void);
void gx_bersih(void);

#ifndef GFX_KEEP_PRINTF
#define printf gx_printf
#endif

#else /* build konsol */
#define gfx_attach(p)                 ((void)0)
#define gfx_scene_set(s)              ((void)0)
#define gfx_push(s)                   ((void)0)
#define gfx_pop()                     ((void)0)
#define gfx_battle_begin(n,j,t,h)     ((void)0)
#define gfx_battle_status(k)          ((void)0)
#define gfx_battle_end()              ((void)0)
#define gfx_event(t,a,b)              ((void)0)
#define gfx_ending(e)                 ((void)0)
#define gfx_combat_state(m,h)         ((void)(m),(void)(h))
#define gfx_opt_info(n,t)             ((void)(n),(void)(t))
#define gfx_journal_sync(t,n)         ((void)(t),(void)(n))
#endif

#endif
