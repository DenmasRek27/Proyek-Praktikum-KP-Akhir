#ifndef GFX_AUDIO_H
#define GFX_AUDIO_H
/* Audio frontend: musik per suasana (crossfade), SFX, mute/volume. Tidak pernah memengaruhi logika game. */
enum { MUS_NONE = -1, MUS_TITLE, MUS_VILLAGE, MUS_FOREST, MUS_SHOP, MUS_SMITH, MUS_BATTLE, MUS_BOSS, MUS_FINAL, MUS_VICTORY, MUS_DEFEAT, MUS_COUNT };
enum { SFX_UI_MOVE, SFX_UI_OK, SFX_UI_BACK, SFX_TEXT, SFX_SLASH, SFX_HIT, SFX_HURT, SFX_CLAW, SFX_FIRE, SFX_HEAL, SFX_POTION, SFX_COIN,
       SFX_CRAFT, SFX_FLEE, SFX_ASSESS, SFX_TALK, SFX_ENEMY_DEATH, SFX_PLAYER_DEATH, SFX_BOSS_DEATH, SFX_BOSS_INTRO, SFX_BOSS_ROAR,
       SFX_VICTORY, SFX_GAMEOVER, SFX_BH_CHARGE, SFX_BH_HIT, SFX_PHASE, SFX_STEP, SFX_COUNT };

void audio_init(void);                 /* aman bila perangkat audio tidak ada: semua fungsi jadi no-op */
void audio_shutdown(void);
void audio_update(float dt);           /* panggil tiap frame (menyuapi stream musik + crossfade) */
void audio_music(int id);              /* ganti lagu dengan crossfade; id sama = tidak berbuat apa-apa */
void audio_sfx(int id);
void audio_duck(int on);               /* kecilkan musik saat jeda */
void audio_toggle_mute(void);
void audio_volume_step(int dir);       /* +1 / -1 (langkah 10%) */
int  audio_muted(void);
int  audio_volume_pct(void);
#endif
