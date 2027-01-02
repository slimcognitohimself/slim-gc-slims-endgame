# Slim's Endgame for modders

What Slim's Endgame does and how it does it, what it shares with other mods, and how another mod can find it, read it,
change its numbers or take a feature over. It matches Slim's Endgame **1.1.1** and the service
`rac2-slims-endgame/api` **version 1**.

- Mod id: `rac2-slims-endgame`. DLL/shared object: `slims_endgame`. Games: Going Commando (`rac2`) on NTSC-U v1.01,
  NTSC-U v2.00 (Greatest Hits) and PAL.
- Source: `src/slims_endgame.c` and the headers it includes. Each header opens with a long comment on its feature; the
  names below (`hit_divide`, `tiers_rows`, ...) are the functions to read.
- The service's header: [`include/slims_endgame_api.h`](../include/slims_endgame_api.h). Copy it into your mod.
- This file and the service are updated for each release on GitHub, not for every build.

## Contents
1. [Finding Slim's Endgame](#1-finding-slims-endgame)
2. [The service](#2-the-service)
3. [Stand-down names](#3-stand-down-names)
4. [What it shares with other mods](#4-what-it-shares-with-other-mods)
5. [Its files](#5-its-files)
6. [Features, one by one](#6-features-one-by-one)

---

## 1. Finding Slim's Endgame

With OpenRAC 1.42 or later, ask for the service in your `on_mods_loaded` callback. A service is only there for mods
that load after its provider until every mod has loaded.

```c
#include "openrac/openrac_mod.h"
#include "slims_endgame_api.h"

static const se_api* g_se;

static void mods_loaded(void* user) {
    g_se = se_api_find(g_api, g_mod); /* NULL: Slim's Endgame isn't on (or is older than 1.1.1) */
    if (g_se) g_api->log(g_mod, OPENRAC_LOG_INFO, "Slim's Endgame found");
}
/* in openrac_mod_load: api->on_mods_loaded(mod, mods_loaded, 0); */
```

- Before calling a function, check it exists: `SE_API_HAS(g_se, filter)`. New functions only ever go at the end of
  the table. If something that is already there changes meaning, the service's version number goes up.
- To know it is on without the service (an older OpenRAC, say), walk `api->mod_count()` / `api->mod_entry()` for the
  id `rac2-slims-endgame`. `se_api.version` is Slim's Endgame's own version (1.1.1 = 10101).
- The older service `rac2-slims-endgame/difficulty` (version 1, `{size, vanilla_damage()}`) stays for Model Swap
  Framework. `se_api.held()` answers the same question.

**Load order.** The mod loaded last runs first: its hooks wrap the others'. Slim's Endgame asks to load after
`rac2-dead-aim` and `rac2-model-swap-framework` (manifest `"load": {"after": [...]}`). If your mod must see numbers
after Slim's Endgame has changed them (a hit's damage, say), load **before** it, so your hook runs inside its hook. Use
`"load": {"before": ["rac2-slims-endgame"]}` in your manifest. To wrap it from outside, load after it.

**Mods it can't run beside.** NG++ (any id containing `ng-plus-plus`) and Platinum Weapons (`rac2-platinum-weapons`,
its older self). It says so in a box and in the log. It reads NG++'s book to offer a refund (section 6.5).

---

## 2. The service

Everything below is called on the game's thread: from your hooks, ticks or callbacks. The return codes are `SE_OK` (0),
`SE_ERR_ARG` (-1: an unknown name, id or value), `SE_ERR_FULL` (-2) and `SE_ERR_REFUSED` (-3: not allowed now). The
functions are in the order they appear in `se_api`.

### 2.1 Reading it

| Function | Answer |
|---|---|
| `mode()` | 0 not chosen yet (plays as Casual), 1 Casual, 2 Hardcore |
| `deathless()` | 0 not Deathless, 1 Deathless so far, 2 lost (a death), 3 Hardcore from part way (no rewards this run) |
| `run()` | 0 the first playthrough, *n* Challenge Mode *n* (the game's count, save progress +0x12) |
| `held()` | 1 while this run is held at the game's own difficulty (the hold prompt): every figure is 1 |
| `figure(which)` | The figure in effect now: `SE_FIGURE_ENEMY_HEALTH`, `_ENEMY_DAMAGE` or `_BOSS_HEALTH`. It accounts for the mode, the run, the hold and stand-downs. It leaves out the planet's share (Grelbin and Yeedil), crystals, and what filters do to a hit |
| `tier(item)` | 0 none (the game's own versions), 1 Hyper ... 15 Singularity (`se_tier_name()`) |
| `platinum(item)` / `gold(item)` | 1 while that weapon is a Platinum / Gold weapon in effect (owned at its last version, bought) |
| `gold_bolts()` | Gold Bolts collected this save (0-5) |
| `health_max()` | Ratchet's most health, counting past 80 (up to 400) |
| `health_pool()` | His health past 80 now: the part the game doesn't hold |

### 2.2 Setting it

| Function | What it does |
|---|---|
| `set_mode(mode)` | Sets 1 Casual or 2 Hardcore, exactly as the prompt's pick does: Deathless, the save's record written at once, `SE_EVENT_MODE` sent. Refused while not in play, from Hardcore back to Casual (never allowed), and while the difficulty prompt is on screen. To run your own difficulty choice instead, stand down `difficulty.prompt` and call this |
| `set_hold(hold)` | 1 holds this run at the game's own difficulty, 0 ends the hold. Refused before the third playthrough (run 2), as the prompt only offers it from then |

### 2.3 Stand-down

`stand_down(name, 1)` asks Slim's Endgame to leave a feature to you, and `stand_down(name, 0)` takes your ask back.
Asks are counted per name: the feature stays off until every mod that asked has taken its ask back. `is_down(name)`
gives the count. Names are in section 3.

- A settings key stood down reads as if the player had set it the way Slim's Endgame does nothing. `bronze_bolts`
  reads off. `lancer_effects_off` reads on (the Platinum effect off). `blitz_flash_off` reads off (the game's flash
  comes back). The settings are read again at once.
- Some settings apply at a level's load, as when the player changes them (the Mining Vehicle, Raritanium x3).
- Stand-down only ever makes Slim's Endgame do less. It can't turn a feature on against the player.

### 2.4 Filters

`filter(what, fn, user)` adds a function that sees a number Slim's Endgame is about to use and returns the one to use;
`unfilter(what, fn, user)` removes it. Up to 8 per number. They run in the order added, each given the last one's
answer. An answer that is NaN or infinite is left out.

```c
typedef double (*se_filter_fn)(void* user, int what, uint32_t a, int32_t b, double value);
```

| `what` | `a` | `b` | `value` |
|---|---|---|---|
| `SE_FILTER_ENEMY_HEALTH` | the moby hit (guest address) | 0 | what the hit's damage is divided by: enemy health x boss health x planet share / crystals. 1 = the game's own. Only asked for enemies, bosses and space targets. Kept above 0 |
| `SE_FILTER_ENEMY_DAMAGE` | the moby that sent the hit | the game's damage | what Ratchet's damage from it is multiplied by (1 = the game's own). The fraction is carried to the next hit. Not asked in space, in the Giant Clank fights or while he plays as Clank |
| `SE_FILTER_WEAPON_XP` | the item | the XP the game gave for the kill | the XP after Slim's Endgame's rules. Units are the game's counters (32 to a point). 0 or below: none |
| `SE_FILTER_HEALTH_XP` | 0 | Ratchet's XP the game gave | his XP after the rules |
| `SE_FILTER_PRICE` | the item | the game's own price (0 for a Gold display) | the bolts asked. 999999999 = out of reach (the vendor refuses). Covers the weapon vendors' lists (tiers, Platinum, Carbonox, the Power Core, Hardcore prices) and the Gold displays. Not the Ship Shack |
| `SE_FILTER_BOLT_PAY` | 1 a Bronze coin, 2 a Cobalt coin | the coin's own value | the bolts the coin pays in all (below its own value takes the difference back) |

### 2.5 Events

`listen(fn, user)` hears every event; `unlisten(fn, user)` stops. Up to 16 listeners. A listener or filter may add or
remove listeners and filters while it is being called.

```c
typedef void (*se_event_fn)(void* user, int what, int32_t a, int32_t b);
```

| `what` | `a` | `b` |
|---|---|---|
| `SE_EVENT_MODE` | 1 Casual, 2 Hardcore (the prompt or `set_mode`) | |
| `SE_EVENT_HOLD` | 1 held, 0 not (the hold prompt or `set_hold`) | |
| `SE_EVENT_TIER` | the item | its tier now (bought or reached by XP) |
| `SE_EVENT_PLATINUM` | the item bought as Platinum | |
| `SE_EVENT_GOLD` | the item bought as Gold | |
| `SE_EVENT_GOLD_BOLT` | which Gold Bolt (0-4) was collected | |
| `SE_EVENT_HEALTH_MAX` | his most health now | before (a level-up or a Nanotech Boost in play; not a load) |
| `SE_EVENT_RUN_BEATEN` | bit 0 Hardcore Beaten, bit 1 Deathless Beaten (as this run earns them) | |

### 2.6 A worked example

```c
/* Prices 10% lower everywhere Slim's Endgame sets them, and its end-of-run screen replaced by ours */
static double cheaper(void* u, int what, uint32_t item, int32_t game, double price) {
    (void)u, (void)what, (void)item, (void)game;
    return price >= 999999999.0 ? price : price * 0.9;
}
static void heard(void* u, int what, int32_t a, int32_t b) {
    (void)u, (void)b;
    if (what == SE_EVENT_RUN_BEATEN) show_my_stats(a);
}
static void mods_loaded(void* user) {
    const se_api* se = se_api_find(g_api, g_mod);
    if (!se) return;
    if (SE_API_HAS(se, filter)) se->filter(SE_FILTER_PRICE, cheaper, 0);
    if (SE_API_HAS(se, stand_down)) se->stand_down("run_stats", 1);
    if (SE_API_HAS(se, listen)) se->listen(heard, 0);
}
```

---

## 3. Stand-down names

Features that have no setting:

| Name | What stops |
|---|---|
| `difficulty.enemy_health` | the enemy-health part of the hit division (bosses' extra, crystals and the Power Core rules stay) |
| `difficulty.enemy_damage` | the enemy-damage multiplier on Ratchet (crystal-fed enemies' extra stays) |
| `difficulty.boss_health` | bosses' extra health |
| `difficulty.prompt` | the difficulty prompt and the hold prompt. A save never asked plays as Casual. Use `set_mode` / `set_hold` |
| `xp.hardcore` | Hardcore's XP cuts (weapons and health) |
| `xp.catchup` | weapon XP x the square root of the enemy-health figure below Ultra |
| `xp.run_kills` | weapon XP paid by this run's kill counts instead of the save's |
| `health_past_80` | health past 80: the pool, its pips, its XP levels, nanotech past 80 |
| `crystals` | Hardcore's crystal-fed enemies (the tendrils, and their 20%-a-crystal shares) |
| `tier_outlines` | the tier outlines round Hyper to Experimental emblems |
| `raritanium_counter` | the Raritanium counter in the Mining Vehicle |
| `gold_bolt_lines` | "n/5 Gold Bolts" on Barlow and the Gadgetron relic notice |
| `run_stats` | the end-of-run stats screen. The rewards are still given and `SE_EVENT_RUN_BEATEN` is still sent |
| `shocker_turret` | the tiered Clank Shocker's Miniturret (it zaps as the game's again) |
| `wrench_catchup` | the wrench's damage catch-up from Challenge Mode 3 |
| `maktar_challenges` | the mod's own challenges on Maktar's arena page |

Every settings key of the manifest (`openrac-mod.json`) can be stood down too:
- `blitz_flash_off`, `zodiac_flash_off`, `hk22_flash_off`, `vaporizer_flash_off`, `nanotech_flash_off`;
- `slim_refund`, `raritanium_x3`, `hud_edges`, `mining_vehicle`;
- `ryno_ricochet`, `zodiac_real_damage`, `zodiac_all_around`;
- `bronze_bolts`, `cobalt_bolts`;
- `xp_grelbin_protopets`, `xp_slow_weapons`, `xp_arena_bosses`, `xp_snivelak_mech`, `xp_barlow`, `xp_half_gadgets`;
- `<weapon>_effects_off` and `<weapon>_visuals_off` for the 16 Platinum weapons;
- `<weapon>_gold_off` for the 5 Gold weapons;
- `<weapon>_obsidian_off` for the 24 tier weapons.

---

## 4. What it shares with other mods

Things another mod may reach for too. Most can't be shared: the port gives them to one mod, or they are a single game
value.

### 4.1 Hook points it wraps

The manifest `hooks` list:

| Hook | What it's used for |
|---|---|
| `rac2.combat.post_hit` (Moby_PostHit) | divides hits on enemies by the difficulty (`hit_divide`); Platinum effects' extra hits |
| `rac2.combat.get_hit` (Moby_GetHitMessage) | reads each hit as its target reads it: enemy hits on Ratchet (+0x20 the sender), stats, the RYNO II's hit |
| `rac2.player.take_damage` (Hero_TakeDamage) | enemy damage multiplier (`take_damage`), then health past 80 takes its share (`pool_damage`) |
| `rac2.moby.record_death` (Moby_RecordDeath) | XP reshaped (`xp_before` / `xp_after`); Bronze coins marked; kills for effects |
| `rac2.player.update` (Hero_Update) | the tick inside the game's: flashes, the Platinum vendors' bodies, Gold glow, crystals, the Zodiac pulse, Clank Zapper credit, the Nanotech flash, events |
| `rac2.hero.update_collection_progress` | the health recount (health past 80, a level-up's effect found) |
| `rac2.player.nanotech_steps` (Hero_NanotechSteps) | levels past the game's table (health past 80's XP bar) |
| `rac2.moby.nanotech_ball.update` | nanotech past 80 goes to the pool |
| `rac2.vendor.build_list`, `.price`, `.draw_list` | the Platinum / Carbonox vendors' lists, tier entries, prices |
| `rac2.item.upgrade` (Item_Upgrade) | a tier, Platinum or Power Core bought |
| `rac2.item.version_color` (Item_VersionColor) | vendor rows' outlines; **also a trampoline** (4.3) |
| `rac2.item.colors` (Item_Colors) | emblem tints; the Weapons screen's outlines |
| `rac2.text.by_id` (Text_ById) | names ("Platinum ", "Gold ", tier names), prompts, the HARDCORE badge, price lines |
| `rac2.bolt.spawn_pickup`, `rac2.bolt.collect` | Bronze / Cobalt coins |
| `rac2.hud.quick_select.draw` | the quick select's two-line names |
| `rac2.moby.crystal_pickup.update` | Raritanium x3 |
| `rac2.level.load` | per-level set-up |

Hooks stack, so your mod can wrap the same ones; load order decides who is inside (section 1).

### 4.2 Things the port gives one mod at a time

- **The moby gate** (`on_moby_update`): Slim's Endgame takes it at load, for the Bronze puff's colour, the
  HK22 / Vaporizer flashes and the Gold Bolts' rings. Another listed mod gets `OPENRAC_HOOK_TAKEN`.
- `moby_drive`: it drives the Mutant Protopet while the stats screen is up, its two Platinum vendor bodies, the Gold
  displays' hidden bolts and the Notak ghost.

### 4.3 Game state it changes

- **UI hook slot 3** (`g_ui->hooks[3]`, the level's `ui_set_hook`): set to the level's Item_VersionColor while the
  Raritanium counter shows (Tabora / Grelbin, in the Mining Vehicle), cleared as it fades.
- **The overlay draw list** (`g_overlay_draw_callback_count` 0x1B160C / functions 0x1BA040 / arguments 0x1BA140 on
  v1.01, v2.00 0x80 lower, PAL as v1.01): while a Nanotech level-up's burst (class 0xCE7) lives, a pair
  (Item_VersionColor, burst | 1) goes first each tick. The burst's own fade pair is pointed at Item_VersionColor too.
- **Item_VersionColor calls with special arguments**: a widget's address (outlines), the burst | 1 or the burst
  (Nanotech flash), and the slot-3 call. A mod that also hooks it should pass on any call it doesn't know.
- **Widget function tables**: 18 HUD widgets get a copy of their class's table, with the draw pointing at
  Item_VersionColor. These are the HUD and Quick Select rings, the grid icon and the HUD's weapon icon. The copies
  are 256 bytes in `guest_block "se_outline_tables"`.
- **Weapon rows**: a tiered weapon's row (the version it is at) carries the tier's damage (+0x70 direct, +0x74
  splash) and max ammo (+0x8E). These are rewritten each tick (`tiers_rows`), and the row's own values come back
  without a tier. The Spiderbot Glove's, Synthenoid's and Clank Zapper's XP goal (+0x6C) is halved below their last
  version. The Blitz Cannon's, Megaturret's and others' speeds and rates (+0x50 / +0x54) are changed while a Platinum
  effect needs them.
- **Level words it swaps for a call and puts back**: the Platinum Bolt glow colours (Gold Bolts), the Tesla Barrier's
  colours (Platinum, purple), the Sheepinator's beam range (x1.5), the Bronze coin puff's colour, the vendor beam
  colour table (Platinum vendors) and the vendors' shared animation globals (`vendor_pace.h`, shared with Model Swap
  Framework).
- **Memory**: `moby_pool_raise(64)` for the RYNO II's rockets, and `guest_text` for names and prompts.
- **Overlays** (`on_overlay_phases`, under and over the game's 2D): the Gold Bolt line's box, the Raritanium counter's
  frame, health past 80's pips, the clash box.
- **Pictures** (`sharp_cells`): the Weapons menu's pictures of Platinum, Gold and Carbonox weapons.
- **The pause menu**: an Endgame section on the Specials page (`ui_specials_item`, OpenRAC 1.43): the Death Tracker, and
  pages on what each Platinum and Gold weapon does.
- **The save**: nothing is written to the memory card or the game's save. Everything per save is in the mod's
  books (section 5), keyed by the save's clock (the 8 bytes the game stamps as it saves).

---

## 5. Its files

All are in the mod's data folder (`api->data_dir`), one record per save clock. They are written only when the game
saves (the clock moves), so a purchase is only kept once the game saves after it.

| File | What it holds |
|---|---|
| `platinum.bin` | 16-byte records: {clock[8], bits[8]}. A bit per item: Platinum and Gold weapons, bits 59-63 the Gold Bolts, bit 58 the format mark. Platinum Weapons 0.8.2's file is read when there is none |
| `tiers.bin` / `tiers2.bin` | the book of tiers: per save, each tier weapon's tier, the mode, Deathless and the reward tags, the hold, the version last asked, Carbonox bought this run, NG++ asked, the arena bosses' first kills and the Maktar mod challenges' wins (tiers2 adds 4 bytes) |
| `runstats.bin` | this run's stats per save (`runstats.h`) |
| `runkills.bin` | this run's kill counts per save, RLE-packed (`runkills.h`) |
| `wrench_rewards.txt` | for Model Swap Framework: a line per tagged save ("clock gp"), and "card gp" for the four card slots now |
| `cache/NN/` | weapon models copied from OpenRAC's extracted levels for the Gold displays (nothing of the game's is shipped) |

---

## 6. Features, one by one

For each feature: what it does, how, its setting and its stand-down name (section 3), and the filters or events that
touch it.

### 6.1 Difficulty

- **Tables** (`endgame.h` CURVES). Each gives the first playthrough, then CM1 to CM6; past CM6 each run adds a step,
  up to the most:

  | | Enemy health | Enemy damage | Bosses' extra |
  |---|---|---|---|
  | Casual | 1, 1, 4, 6, 9, 11, 13 (+2, most 100) | 1, 1, 1.5, 1.75, 2, 2.25, 2.5 (+0.25, most 5) | 2, 1.5, 2.5, 3, 3.5, 3.75, 4 (+0.25) |
  | Hardcore | 1.5, 1.5, 5, 7, 10, 12, 15 (+2, most 100) | 1.25, 1.25, 1.75, 2, 2.25, 2.5, 3 (+0.25, most 10) | 2.5, 2, 3, 3.5, 4, 4.5, 5 (+0.5) |

  These sit on top of the game's own Challenge Mode scaling, which `moby_scale_by_difficulty` applies once a level, per
  planet.
- **Enemy health.** Every hit posted on an enemy (Moby_PostHit, and the hit as it is read) has its damage divided by
  health x (boss ? bosses' extra : 1), NG++'s method (`hit_divide`, `hit_divisor`).
  - Breakables, crates and crystals aren't divided.
  - Chainblade and the B2 Brawler use Casual's figures in Hardcore too.
  - Bosses: Swamp Monster I (arms, eye) and II, Chainblade, the B2 Brawler, the Thug helicopter, the Thief, the
    Arachnoid, the Megapede and the Mutant Protopet (`BOSS_OF`).
  - Never divided: Snivelak's mech (`mech_part`), the Giant Clank fights (levels 22, 23), hits while he plays as Clank,
    his own side in space, and Wupash on Hardcore's first playthrough.
  - Grelbin and Yeedil (not bosses): this run's rise over the first playthrough's figure x1.1, to the same most.
  - Filter `SE_FILTER_ENEMY_HEALTH`. Stand-down `difficulty.enemy_health` / `difficulty.boss_health`.
- **Enemy damage.** An enemy's hit on Ratchet (Hero_TakeDamage, after Moby_GetHitMessage saw it come from another moby)
  is multiplied by the damage figure, with the fraction carried to the next hit (`take_damage`). Falls, lava and
  similar aren't. Not in space, the Giant Clank fights or as Clank. Filter `SE_FILTER_ENEMY_DAMAGE`. Stand-down
  `difficulty.enemy_damage`.
- **The prompts.** The difficulty prompt comes 150 frames of play after a new game or a save's load, once per save
  and again once per new version. Cross picks Casual, Circle Hardcore; Hardcore is never undone. From the third
  playthrough the hold prompt follows: "Hold the difficulty until the next run" puts every figure at 1 for this run
  (`g_dhold`, kept per save). Events `SE_EVENT_MODE`, `SE_EVENT_HOLD`. Stand-down `difficulty.prompt`;
  `set_mode` / `set_hold`.
- **Deathless** (`runstats.h`): a Hardcore run with no death since its start.
- **The wrench** (1.0.6): from CM3 on, the wrench's hits (class 71, every version and Model Swap Framework's) are
  multiplied by this run's enemy-health figure over CM2's. Stand-down `wrench_catchup`.
- **Crystal-fed enemies** (`crystals.h`, Hardcore): a Desert Dune Monster within 30 units of a Desert Crystal Shell
  (Tabora), or an Arctic Leviathan within 50 of a moonstone breakable (Grelbin), gets an electric tendril. For each
  crystal it takes x0.8 and deals +20%. Stand-down `crystals`.

### 6.2 Experience

All in `xp_before` / `xp_after` around Moby_RecordDeath. The game's addition to each weapon's counter and to
Ratchet's is read and reshaped.

- The fixes, each a setting:
  - `xp_grelbin_protopets`: Grelbin's Protopets give Damosel's XP (x202/338).
  - `xp_slow_weapons`: the Lancer, Gravity Bomb, Blitz Gun, Pulse Rifle and Lava Gun get 35% less below their last
    version.
  - `xp_arena_bosses`: the first kill of Chainblade or the B2 Brawler gives 1.5x Swamp Monster I's XP; the Arachnoid
    or the Megapede 2x.
  - `xp_barlow`: Barlow x0.85.
  - `xp_snivelak_mech`: the mech, which never goes through SetDeathBits, gives 4x Swamp Monster I's XP as it goes down
    (state 17).
  - `xp_half_gadgets`: the Spiderbot Glove, Synthenoid and Clank Zapper need half the XP for their versions (row
    +0x6C halved).
- **Hardcore**: weapon XP -40% (-20% toward a tier, and at every version for Platinum and Gold weapons). Health XP
  x0.6, or x0.3 once his most health is 40 or more. Stand-down `xp.hardcore`.
- **Catch-up** (1.0.3): below Ultra, a kill's weapon XP x the square root of this run's enemy-health figure over the
  first playthrough's. Stand-down `xp.catchup`.
- **This run's kills** (`runkills.h`): the game pays less for a placed enemy killed again, and its counts never clear.
  From CM1, a kill pays by this run's count when that is higher. Stand-down `xp.run_kills`.
- **Kill credit**: Clank Zapper kills (1.0.2, `zap_credit`) and tiered Walloper punches (1.0.22) are credited to the
  right weapon.
- Filters `SE_FILTER_WEAPON_XP`, `SE_FILTER_HEALTH_XP`. Not asked for the XP the mod gives itself (the mech, the
  arena bosses' first kills).

### 6.3 Health past 80

`overhealth.h`. Health XP keeps buying levels past the game's table, each costing more at the rate its last levels
do, up to 400.

- The game's max stays 80. The rest is the mod's pool:
  - A hit (after the difficulty) takes from the pool first.
  - Nanotech past 80 fills it.
  - It fills as the game fills its own health.
- The pips show over the game's 80, in layers of colour (81-160 orange, 161-240 yellow, 241-320 blue, 321-400
  magenta). They aren't drawn when another mod has hidden the game's pips (HD HUD).
- `health_max()`, `health_pool()`, event `SE_EVENT_HEALTH_MAX`. Stand-down `health_past_80`.
- The Nanotech level-up's white screen flash: section 6.13.

### 6.4 Tiers: Hyper to Singularity

`tiers.h`, `tiers_data.h` (the user's sheet).

- The 24 weapons (`TW`) climb these tiers:

  | Tier | How it's reached | From |
  |---|---|---|
  | Hyper | bought at the weapon vendors | CM2 |
  | Seraph | XP | |
  | Quantum | bought | CM3 |
  | Experimental | XP | |
  | Carbonox | bought at the Carbonox vendor on Yeedil | CM3, 4 a run |
  | Carbonox II to X, Singularity | XP | |

- Hyper needs the weapon at Ultra (Mega for the Gadgetron weapons, its first version for the Zodiac and RYNO II,
  its second for the Black Sheepinator and Clank Shocker). It also needs Platinum, or Gold for the Gadgetron weapons;
  neither for the Zodiac, RYNO II or Clank Shocker.
- A tier is the mod's, per save: the game's versions never change. The row carries the tier's damage and max ammo
  (section 4.3).
- Names: "Platinum Hyper Tetrabomb Gun" ... "Carbonox X Tetrabomb Gun". Icon colours are per tier; Carbonox X wears
  obsidian (setting `<weapon>_obsidian_off`).
- A tier by XP is given when the weapon is in hand, with the game's banner, animation and sound.
- Hardcore: tier prices +25% (rounded down to 25,000), Carbonox +2,500,000.
- `tier()`, event `SE_EVENT_TIER`, filter `SE_FILTER_PRICE`.
- **Tier outlines** (`outlines.h`, 1.0.24): Hyper to Experimental emblems get a two-pixel outline in the tier's colour.
  The game itself draws it, with its own `GetIconFrame` and `hud_draw_sprite_gradient`, at each place it draws the
  emblem, so texture packs' icons are outlined too. Stand-down `tier_outlines`.

### 6.5 NG++ refund

`ngpp.h`. With NG++ off, the first time a save that NG++'s `tiers.txt` knows is played, the mod offers a refund:
- NG++ weapon steps and armour tiers in bolts, ship tiers in raritanium;
- NG++ XP pooled per weapon, fed into its tiers once it is Hyper.

It asks once per save.

### 6.6 Platinum weapons

- **Who can buy.** 16 weapons, owned at their second version or later. The vendors:
  - Todano sells the 100,000 + 2 Platinum Bolt ones: Heavy Lancer, Multi-Star, HK22, Vaporizer, Blitz Cannon,
    Megarocket, Tankbot, Black Sheepinator.
  - Grelbin sells all 16. The other eight cost 150,000 + 2: Mini-Nuke, Megaturret, Kilonoid, Tesla Barrier, Plasma
    Storm, Heavy Bouncer, Tetrabomb, Meteor Gun.
  - Hardcore +25%.
- **The vendors.** The game's own Megacorp Vendor (class 11) at each place, run inside Slim's Endgame's tick with
  platinum screens, logo and beam, and PLATINUM lettering (`assets/platinum_letters.glb`). Triangle opens the game's
  vendor with the mod's list (Vendor_BuildList, Vendor_Price, Item_Upgrade).
- **The look.** `weapon_look` on shots, blasts and effects; `moby_material` on guns, bots and turrets, re-sent every
  tick. Names get "Platinum "; the Weapons menu gets its own pictures. Setting `<weapon>_visuals_off`.
- **The effects.** Setting `<weapon>_effects_off`. Damage is always the owned version's or tier's.
  - Heavy Lancer: every 5th hit on an enemy (the 1st, 6th, 11th...) pushes it 2 units away.
  - Mini-Nuke: a field as wide as its blast: for 4 s, every enemy in it takes 5% of the blast's damage a second.
  - Multi-Star: thrown on the move (the Miniturret Glove's way). Discs last twice as long and twice as many hits.
  - HK22: smart targeting: with 3 or more enemies in sight within 35 units, each missile takes the nearest one no
    other missile has.
  - Vaporizer: bolts fly 3x as far, and a held trigger fires a 3-shot burst.
  - Megaturret: its turrets' missiles are 3x as fast, and a turret that kills is as new again.
  - Blitz Cannon: +20% fire rate for 4 s a kill, each kill its own.
  - Kilonoid: +2% damage and fire rate for every Kilonoid hit that enemy has taken, up to +100%.
  - Meteor Gun: without a lock-on, shots go straight, level (or at the reticle in first person), faster and falling
    less.
  - Heavy Bouncer: child bombs go off only on enemies.
  - Megarocket Cannon: two ticks after each blast, every enemy within 10 units the rocket didn't hit takes its damage.
  - Plasma Storm: as the orb's flight ends, one more arc at every enemy within 15 units.
  - Tetrabomb: mines fly 2x as fast.
  - Tankbot / Spiderbot: twice the time, and they don't blow up on touching an enemy.
  - Black Sheepinator: beam range x1.5. An enemy a Dark Sheep's explosion hurts takes 30% more from every hit for
    15 s.
  - Tesla Barrier: it's purple. While it's up, damage it takes and its arcs deal is added up; when it goes, every
    enemy within 25 units is hit for 30% of that, with a tendril.
- **Slim Refund** (`slim_refund`): Platinum Bolts spent on the old Ship Shack mods come back.
- **Slim's weapon mods in raritanium**: the Ship Shack's weapon mods cost 30 raritanium per Platinum Bolt.
- `platinum()`, event `SE_EVENT_PLATINUM`, filter `SE_FILTER_PRICE`.

### 6.7 Gold Bolts and Gold weapons

- **Gold Bolts.** Five real Platinum Bolts (class 1134), spawned on five planets, tinted gold and hidden from the
  Mapper.
  - They use spare entries of the collected table, so they never count as Platinum Bolts.
  - The pickup reads "You found an old Gold Bolt!".
  - Their rings and sparkles are made gold as they are drawn (`gold_near`).
  - A "Gadgetron relic" notice shows on a planet still holding one, and "n/5 Gold Bolts" shows on Barlow (stand-down
    `gold_bolt_lines`).
  - Event `SE_EVENT_GOLD_BOLT`, `gold_bolts()`.
- **Gold weapons.** Visibomb, Tesla Claw, Decoy Glove, Bomb Glove and Walloper, on displays in Barlow's Gadgetron room.
  - Each needs the weapon owned, its bolts and a Gold Bolt. The displays are OpenRAC's extracted models, drawn as
    props; Triangle buys.
  - Effects (setting `<weapon>_gold_off`):
    - Visibomb: a direct hit marks an enemy, +20% from every hit for 10 s, each stack its own. A bigger blast.
    - Tesla Claw: ammo 20% faster, 60% shorter waits, and a second and third target.
    - Decoy Glove: 5% tougher and its blast 5% stronger per enemy after it.
    - Bomb Glove: a kill throws a half-damage bomb at the next enemy.
    - Walloper: no stagger while punching. +10% damage, speed and reach for 30 s a kill.
  - Event `SE_EVENT_GOLD`, `gold()`, filter `SE_FILTER_PRICE` (b 0).

### 6.8 Bronze and Cobalt bolts

`bronze.h`.
- **When.** Hardcore from CM1, Casual from CM2: a listed enemy's bolt coins are Bronze at 50% (100% for the Arctic
  Leviathan, Dune Monster, Notak's Thug Ships and Hover Tanks). From CM2, Cobalt on the main list and Bronze on a late
  list.
- **Pay.** Bronze pays 1,300 x (multiplier + 3) on Casual, x multiplier on Hardcore. Cobalt pays 2,000 x (+5) /
  x multiplier.
- **Look and sound.** They are drawn in their colour, fly slower and chime lower.
- Settings `bronze_bolts`, `cobalt_bolts`. Filter `SE_FILTER_BOLT_PAY`.

### 6.9 Space combat

`space.h`.
- **Mega space weapons.** In Challenge Mode, Slim's Ship Shack sells a Mega version of each bought space weapon for
  bolts. Mega deals 2x and Ultra 3x, then +10% a tier. Ship kills level it, up to the run's cap.
- **The Carbonox Starship Power Core.** 10,000,000 at the Carbonox vendor once all are Experimental. From then on,
  space combat is the base game's.

### 6.10 Other weapons

- **RYNO II ricochet** (`ryno.h`, `ryno_ricochet`): from Hyper, a rocket that hits sends one more (two in a chain
  from Carbonox, three at Singularity). It is the game's own rocket, steered through its state.
- **Zodiac** (`zodiac.h`):
  - `zodiac_real_damage`: the pulse deals 1.8x the weapon's damage as real hits (the difficulty applies), in place
    of the game's kill-under-100 rule.
  - `zodiac_all_around`: it hits off screen and behind him too.
- **Clank Shocker turret** (`shocker.h`): from Hyper, a use is 30 s of Miniturret fire from Clank, each hit a sixth
  of the Shocker's damage. Stand-down `shocker_turret`.

### 6.11 Maktar's arena

`maktar.h`. Right past the last open challenge turns to the mod's challenges, run in the Ultimate Challenge's slot:
its record, name and wins are swapped in for the page and put back after. The wins are kept in the book. Stand-down
`maktar_challenges`.

### 6.12 End of run

`runstats.h`.
- **The screen.** When the Mutant Protopet reaches state 21, its update is held and a stats screen shows:
  - deaths, damage taken and dealt, favourite weapon;
  - wrench swings, gadget uses, arena rounds;
  - bolts and raritanium collected and spent, Platinum and Gold Bolts;
  - the most-killed enemies.

  X lets the game go on.
- **Rewards.** On the first playthrough on Hardcore, the Challenge Mode save gets the Hardcore Beaten tag, and
  Deathless Beaten with no death. These are written to `wrench_rewards.txt` for Model Swap Framework's wrenches.
- **The Death Tracker** (pause menu, Specials, Endgame): deaths for this game and for each save on the card, with each
  save's mode.
- Event `SE_EVENT_RUN_BEATEN`. Stand-down `run_stats` (the screen only).

### 6.13 HUD and menus

- **The HARDCORE badge** (`hcbadge.h`): "HARDCORE - " before OpenRAC's MODS badge on Hardcore saves' slots.
- **Quick select names**: two lines, drawn with the game's font.
- **The Raritanium counter** (`rcounter.h`): in the Mining Vehicle on Tabora and Grelbin, a mirror of the game's crystal
  counter.
  - Its frame is a mod overlay. The game draws its icon and count through UI hook slot 3.
  - `hud_edges` moves it out with OpenRAC's HUD at Edges.
  - Stand-down `raritanium_counter`.
- **Light Sensitivity**. Each option holds a flash back without touching the rest of the effect:
  - `blitz_flash_off`, `zodiac_flash_off`: the gun in hand's pvars, around Hero_Update.
  - `hk22_flash_off`, `vaporizer_flash_off`: their explosions' flash flag, from the moby gate.
  - `nanotech_flash_off`: the level-up burst's fade, drawn through the overlay list with its timer where the white is 0.

### 6.14 Tabora and Grelbin

- `raritanium_x3`: crystals mined give 3x.
- `mining_vehicle`: the Mining Vehicle is 30% slower and takes about 4x the hits.

---

*Kept up to date for each GitHub release of Slim's Endgame. If something here is wrong for the version you have, the
source is the authority: each feature's header comment says what it does and how.*
