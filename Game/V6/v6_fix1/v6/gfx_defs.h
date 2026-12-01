#ifndef GFX_DEFS_H
#define GFX_DEFS_H
/* Konstanta bersama antara logika game (hook) dan frontend grafis. Tanpa dependensi. */

enum { GFX_SC_PROLOG, GFX_SC_DAY, GFX_SC_RANDOM, GFX_SC_SHOP, GFX_SC_SMITH, GFX_SC_BATTLE, GFX_SC_ENDING };

enum {
    GFX_EV_PLAYER_ATTACK,  /* a = damage, b = HP musuh setelah serangan */
    GFX_EV_ENEMY_ATTACK,   /* a = damage ke pemain */
    GFX_EV_ENEMY_DEATH,
    GFX_EV_PLAYER_DEATH,
    GFX_EV_POTION,         /* a = jenis ramuan */
    GFX_EV_ASSESS,
    GFX_EV_TALK,
    GFX_EV_FLEE,
    GFX_EV_BOSS_INTRO,
    GFX_EV_ROB,            /* merampok pedagang */
    GFX_EV_BLACKHOLE,      /* a = damage Kesehatan (boss pamungkas) */
    GFX_EV_PHASE,          /* boss memasuki fase 2 */
    GFX_EV_SPECIAL_ATK,    /* a = damage, b = HP musuh setelah jurus */
    GFX_EV_BOSS_SKILL      /* a = damage ke pemain (0 = tanpa damage), b = 0 lolongan, 1 pasir, 2 napas api */
};

/* Bit status pertarungan (GfxView.stFlags) */
enum { GFX_ST_P_BURN = 1, GFX_ST_P_BLIND = 2, GFX_ST_P_GUARD = 4, GFX_ST_E_POISON = 8, GFX_ST_E_BLEED = 16, GFX_ST_E_HOWL = 32 };

enum { GFX_TARGET_MUSUH, GFX_TARGET_PEDAGANG, GFX_TARGET_BOSS };

#endif
