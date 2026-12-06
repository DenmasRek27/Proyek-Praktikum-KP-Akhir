# PLAN 0.6.1 — Syntax Odyssey dev-build

Base: **0.6.0 dev-build, Fix 3** (the user's current tree). Donor: **1.0.0-alpha.1** ("5.2 release").
Feature version 0.6.x; bug fix numbering continues from V6.

> **Status of this plan.** Written from V6 *Fix 1* source (the only V6 source I have seen) and the 1.0.0-alpha.1 source.
> Anything marked `CHECK` must be confirmed against the Fix 3 tree before coding. Numbers marked `TUNE` are starting
> values to be measured with `sim`, not final balance. Nothing here has been compiled.

## 0. Ground rules

1. **Conservative.** Preserve 0.6.0 behaviour unless this plan says otherwise. Current combat actions stay as they are.
2. **One system per function.** One `Player`, one dice, one energy pool, one age.
3. **Measure, don't guess.** Every balance change is run through `sim` before and after.
4. **No new assets.** 0.6.1 reuses existing icons (`ICO_BAG` for the Backpack), music, and SFX.
5. **Ship a complete tree.** The Fix 1 zip lacked `version.h` and the Makefile. 0.6.1 must include both.

## 1. Scope

### Kept from 0.6.0 (all of it, with the changes in §2)
Karma events, player special moves (6), boss moves (4 bosses), merchant encounter, herbalism, action-tree preview (D / `?N`),
key repeat, `sim` bot, location/age enemy scaling, risky-action encounter bias, gold fix, starvation, Fugitive ending.

### Ported from 1.0.0-alpha.1
| ID | Feature | Notes |
|---|---|---|
| A18/A19 | Six Jalur with tiers and perks | Add drawbacks (§2.4) |
| A16 | Six weather types | Reworked: prices, friendliness, event odds (§2.3) |
| A17 | Sub-events | Expanded (§3) |
| A12 | Story registry | Expanded (§3) |
| A15 | Random story start, weighted by choices | Reworked (§3) |
| A13 | One action = one nature (normal OR risky) | Audit pass (§3) |
| A27 | More potion effects | Five types kept, effects widened (§2.5) |
| A28 | Potion cap | Reworked: 10 combined, Backpack to 25 (§2.5) |
| A31/A32/A33 | Shop, Membership, path discount | Discounts stack (§2.2) |
| A35 | Endings | Fugitive added, Poverty removed; path endings kept |
| A36 | Journal | Ported; includes the pause-menu fix |
| A37 | Audio | Reworked: no in-game volume control |

### Dropped / deferred
- **Dropped:** A6 (flat living cost), A9 (story-card hub), A23 (new combat actions), A37 volume keys.
- **Deferred to 0.6.2+:** skill-learning locations, more skills, landmark system ("Pergi ke..."), more equipment (A29), Mining/NPC/Quest.
- **Undecided, defaults used:** A20 (path ending threshold stays 36 points), A21 (flag bitfield stays 128 bits), A34 (dice kept, see §2.6).

## 2. Specifications

### 2.1 Life, stats, survival (B1–B6)
- Ages 1→106, jump +5 until 16, then +10. 3 action days + 2 random days per year. Bosses at 16 / 46 / 86, Duskit at 106.
- Start stats **60 / 55 / 18 / 15** (Health / Mental / Wealth / Reputation). Energy 3 (age ≤16), 5 (adult), +3 Membership.
- Living cost by age: **3 / 6 / 9** (`CHECK` exact age bands in Fix 3). Yearly recovery **5** (+ Akar bonus).
- Wealth 0 = starvation each day: Health −6, Mental −3. Poverty ending stays removed.
- Fail if Health or Mental ≤ 0.

### 2.2 Pricing (single formula)
```
price = max(1, round(base * (1 + surcharge) * (1 - discount)))
surcharge = karma(+25% at ≤ -20) + weather(-5%..+10%)          [additive]
discount  = karma(30% at > +40) + path(Kantong + Kawan Pasar, cap 20%) + merchant(30%)   [additive, total cap 60%]
```
- Karma 30% + path 20% = **exactly 50%** as specified (additive, not multiplicative).
- The 60% total cap only matters when buying from the traveling merchant. `TUNE`.
- Applies to potions, ore, Backpack, blacksmith upgrades. Membership is exempt (fixed 40).

### 2.3 Karma (range −50…+50) and weather
| Karma | Effect |
|---|---|
| > +40 | 30% shop discount |
| > +30 | blessing events can occur |
| > +15 | villagers help you |
| −14…+15 | neutral |
| ≤ −20 | prices +25% |
| ≤ −25 | merchants refuse to trade |
| ≤ −35 | dark events; **permanent Fugitive mark** (never cleared) |

- Fugitive ending: age 106 with the mark set. `CHECK` how Fix 3 currently decides this (changelog says ≤ −40).
- Karma flags are recomputed each day by the existing refresh routine; move the numbers into named constants in one header.

Weather (all `TUNE`):
| Weather | Prices | Villager mood | Bad-event odds | Good-event odds |
|---|---|---|---|---|
| Cerah | −5% | +2 | ×0.8 | ×1.2 |
| Gerimis | 0 | −1 | ×1.1 | ×1.0 |
| Berkabut | +5% | −1 | ×1.3 | ×0.9 |
| Berangin | 0 | 0 | ×1.0 | ×1.0 |
| Dingin | +10% | −2 | ×1.2 | ×0.8 |
| Panas | +5% | −2 | ×1.1 | ×0.9 |

Villager mood is an offset applied to Reputation gains from social actions and to the "villagers help" roll.
Bad/good event odds scale the chance of risky-action encounters and of blessing/dark events.

### 2.4 Jalur perks and drawbacks (`TUNE`)
Perks stay as in 1.0.0 (tier × value). New drawbacks start at tier 2 so early investment is never punished.
| Path | Perk per tier | Drawback (tier ≥ 2) |
|---|---|---|
| Pedang | +3 damage | −1 Mental at year end |
| Akar | +5 potion heal, +2 yearly recovery | −1 damage |
| Kertas | +2 dice bonus | −1 yearly recovery |
| Kantong | −1 gold on prices | −1 villager mood at tier 3 |
| Langkah | +15 flee chance, bad weather softened | +1 living cost |
| Lentera | +3 karma bias, +3 yearly Mental | −1 damage |

### 2.5 Potions, Backpack, merchant
- **Potion cap: 10 combined** across all types. **Backpack: 60 gold, one-time, raises cap to 25.** `TUNE`
- Overflow: item is lost with a visible "tas penuh" note (existing behaviour).
- Five types stay; widen effects (candidates, to be confirmed with you before coding):
  Healing (+Health), Strength (combat damage), Luck (karma bias for the day), Energy (+energy), Calm (+Mental, small chance to clear a status).
- **Traveling merchant:** target mix **80% enemy / 20% merchant** (`CHECK` current ratio in Fix 3).
  Options: trade (shop catalogue at 30% off), rob and kill (real fight, Karma −15), leave.
  Refuses to trade at karma ≤ −25. This is the "Oh, I'm lucky" encounter, so it should feel rewarding.

### 2.6 Dice (A34, your call → default)
Keep the five-level dice internally (karma, weather, and perks all feed it), but **do not print the tier names**
unless a debug flag is on. Players see the stat changes only. Removing the dice would break karma and perks.

### 2.7 Audio (A37)
Master volume fixed at 100%. Remove M / − / = handling and the volume toast; remove the matching line from the Controls screen.
Keep pause ducking. Keep per-SFX gains.

## 3. Story content
- **A15 random story start:** random-day openers pick weighted by (1 + path points ÷ 3) for the opener's path. Choosing a child adds its path points,
  so later random days lean toward your path. This reuses the Jalur point system rather than adding a new one.
- **A13 audit:** every action row is exactly one mode (normal OR risky OR guaranteed OR story). Find any pair of rows that are the same activity
  at two risk levels and rewrite one as a different activity.
- **A14:** keep one-time actions for story beats; drop the "free action once per day" rule.
- **A11/A12 expansion targets (proposal):** sub-events 4 → 10; at least one new 4-action branch per path (6 total); 6 new random-day openers.
  **I will draft outlines for your approval before writing any story text.**

## 4. Journal port (A36)
Port `journal.c/.h` and `journal_ui.c` as-is. Add one thin wrapper, `catat()`, called at: day start, each action label/continuation,
combat result, boss defeat, year end, ending.
Pause-menu fix (also review Fix 3 for the same pattern):
```c
/* render.c, gfx_run(): last statement inside `if (paused) { ... }` */
in = none;
```
Test: Enter on "Jurnal Perjalanan" keeps it open; Enter on "Lanjutkan" does not confirm a game menu option.

## 5. Phases
| # | Phase | Deliverables | Exit test |
|---|---|---|---|
| 0 | Intake | Fix 3 source received; `CHECK` items resolved | Compiles on MinGW GCC |
| 1 | Foundations | Stats, living cost, starvation, karma constants/thresholds, Fugitive mark | `sim` baseline recorded before and after |
| 2 | Economy | Price formula, Backpack, potion cap, merchant 80/20 and 30% off | Price unit checks (50% exact stack; 60% cap) |
| 3 | Paths and weather | Drawbacks, weather table | `sim`: no path strictly dominant |
| 4 | Combat check | Verify 0.6.0 moves intact; boss telegraph audit | Existing fights unchanged except enemy/merchant ratio |
| 5 | Story | Weighted openers, A13 audit, sub-events and branches (after your approval of outlines) | Action-tree validator: 0 errors |
| 6 | Journal and audio | Journal port, pause fix, fixed volume | Manual test in §4 |
| 7 | Release | `version.h` 0.6.1, Makefile, flat folder layout | Clean build from the zip alone |

## 6. Risks
- **Death spiral:** starvation + 25% price surcharge + weather surcharge + higher living cost. Test the combination at karma −20 first.
- **Weather scope:** touches prices, mood, and event odds. Land it after the economy is stable.
- **Data format drift:** V6 uses `Aksi`; 1.0.0 uses `AksiCerita`. Port content by hand, not by file copy.
- **Dev-C++ includes:** keep every header in the same folder as the `.c` files so no include path is needed.
- **Unverified:** the raylib build has only been syntax-checked upstream, and none of this has been run.

## 7. Decisions still open
1. Specific potion effect values (§2.5): I will propose, you approve.
2. Whether the Backpack price (60) and the 60% total discount cap feel right after `sim`.
3. Story outlines for §3.
