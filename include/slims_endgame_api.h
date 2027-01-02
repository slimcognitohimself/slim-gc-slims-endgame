/* Slim's Endgame's service for other OpenRAC mods: "rac2-slims-endgame/api".
 *
 * Copy this header into your mod. docs/MODDING.md (in Slim's Endgame's repository) says what each feature of
 * Slim's Endgame does and how, and how to work beside it with what is here.
 *
 * Finding it (OpenRAC 1.42 on): in your on_mods_loaded callback,
 *
 *     const se_api* se = se_api_find(api, mod);  // NULL: Slim's Endgame isn't loaded (or is older than 1.1.1)
 *
 * Then check a field is there before calling it: SE_API_HAS(se, field). Slim's Endgame only ever adds fields at the
 * end of se_api, and the service's version only goes up when something already here changes meaning.
 *
 * Everything is called on the game's thread (your hooks, ticks and callbacks are), never from another thread.
 * Return codes: SE_OK 0, SE_ERR_ARG -1 (unknown name, id or value), SE_ERR_FULL -2 (no room left), SE_ERR_REFUSED -3
 * (not allowed now; each function says when).
 *
 * Other mods can't turn a feature on against the player: stand_down() only ever makes Slim's Endgame do less, and
 * the player's settings still decide everything else.
 *
 * SPDX-License-Identifier: MIT */
#ifndef SLIMS_ENDGAME_API_H
#define SLIMS_ENDGAME_API_H

#include <stddef.h>
#include <stdint.h>

#define SE_API_SERVICE "rac2-slims-endgame/api"
#define SE_API_VERSION 1u

enum { SE_OK = 0, SE_ERR_ARG = -1, SE_ERR_FULL = -2, SE_ERR_REFUSED = -3 };

/* figure(which) */
enum {
    SE_FIGURE_ENEMY_HEALTH = 0, /* enemies take hits divided by this (on top of the game's own Challenge Mode health) */
    SE_FIGURE_ENEMY_DAMAGE = 1, /* an enemy's hit on Ratchet is multiplied by this */
    SE_FIGURE_BOSS_HEALTH = 2   /* a boss's hits are divided by this too */
};

/* filter(what, ...): numbers Slim's Endgame is about to use. Your filter gets its value and returns the one to use.
 * Filters run in the order they were added, each given the last one's answer. */
enum {
    SE_FILTER_ENEMY_HEALTH = 0, /* a: the moby hit (guest address), b: 0. Value: what the hit's damage is divided by
                                 * (enemy health x boss health x planet / crystals; 1 = the game's own). Kept above 0 */
    SE_FILTER_ENEMY_DAMAGE = 1, /* a: the moby that sent the hit, b: the game's damage. Value: what Ratchet's damage
                                 * from it is multiplied by (1 = the game's own) */
    SE_FILTER_WEAPON_XP = 2,    /* a: the item, b: the XP the game gave for the kill. Value: the XP after Slim's
                                 * Endgame's rules. XP is in the game's own units (its counters, 32 to a point) */
    SE_FILTER_HEALTH_XP = 3,    /* a: 0, b: Ratchet's XP the game gave for the kill. Value: after the rules */
    SE_FILTER_PRICE = 4,        /* a: the item, b: the game's own price. Value: the bolts a vendor asks
                                 * (999999999 = out of reach: the vendor refuses) */
    SE_FILTER_BOLT_PAY = 5,     /* a: 1 a Bronze coin, 2 a Cobalt coin, b: the coin's own value. Value: the bolts it
                                 * pays in all */
    SE_FILTER_COUNT = 6
};

/* listen(): what Slim's Endgame tells you as it happens */
enum {
    SE_EVENT_MODE = 0,       /* a: 1 Casual, 2 Hardcore: chosen (the prompt, or set_mode) */
    SE_EVENT_HOLD = 1,       /* a: 1 this run held at the game's own difficulty, 0 not (the hold prompt or set_hold) */
    SE_EVENT_TIER = 2,       /* a: the item, b: its tier now (1 Hyper ... 15 Singularity: se_tier_name) */
    SE_EVENT_PLATINUM = 3,   /* a: the item bought as a Platinum weapon */
    SE_EVENT_GOLD = 4,       /* a: the item bought as a Gold weapon */
    SE_EVENT_GOLD_BOLT = 5,  /* a: which of the five Gold Bolts (0-4) was collected */
    SE_EVENT_HEALTH_MAX = 6, /* a: Ratchet's most health now (past 80 counted), b: before */
    SE_EVENT_RUN_BEATEN = 7  /* the Mutant Protopet beaten (the stats screen's moment). a: bit 0 Hardcore Beaten,
                              * bit 1 Deathless Beaten, as this run earns them (0 none) */
};

typedef double (*se_filter_fn)(void* user, int what, uint32_t a, int32_t b, double value);
typedef void (*se_event_fn)(void* user, int what, int32_t a, int32_t b);

typedef struct se_api {
    uint32_t size;    /* sizeof this table as Slim's Endgame built it */
    uint32_t version; /* Slim's Endgame's own version: major x 10000 + minor x 100 + patch (1.1.1 = 10101) */

    /* --- the save and the run -------------------------------------------------------------------------- */
    int (*mode)(void);         /* 0 not chosen yet (plays as Casual), 1 Casual, 2 Hardcore */
    int (*deathless)(void);    /* 0 not Deathless, 1 Deathless so far, 2 lost (a death), 3 Hardcore from part way */
    int (*run)(void);          /* 0 the first playthrough, n Challenge Mode n (the game's count) */
    int (*held)(void);         /* 1 while this run is held at the game's own difficulty (figures all 1) */
    float (*figure)(int which); /* SE_FIGURE_*: the figure in effect now (mode, run, hold). Not the planet's or a
                                 * crystal's share, nor what a filter does to a hit */
    int (*set_mode)(int mode); /* 1 Casual or 2 Hardcore, as the prompt would set it (Deathless, the book, the save).
                                * SE_ERR_REFUSED: Hardcore back to Casual (never), or the prompt is on screen */
    int (*set_hold)(int hold); /* 1 hold this run at the game's own difficulty, 0 end the hold.
                                * SE_ERR_REFUSED: before the third playthrough (run 2), as the prompt */

    /* --- weapons and Ratchet ----------------------------------------------------------------------------- */
    int (*tier)(int item);      /* 0 none (the game's own versions), 1 Hyper ... 15 Singularity */
    int (*platinum)(int item);  /* 1 a Platinum weapon in effect now (owned, at its last version), else 0 */
    int (*gold)(int item);      /* 1 a Gold weapon in effect now, else 0 */
    int (*gold_bolts)(void);    /* Gold Bolts collected this save (0-5) */
    int (*health_max)(void);    /* Ratchet's most health, past 80 counted (up to 400) */
    int (*health_pool)(void);   /* his health past 80 now (the part of it the game doesn't hold) */

    /* --- leaving a feature to your mod -------------------------------------------------------------------- */
    /* what: a feature's name (docs/MODDING.md, "Stand-down names"): any of Slim's Endgame's settings keys, or one of
     * the names of the features that have no setting ("difficulty.enemy_health", ...). down 1 asks it to stop, 0 takes
     * your ask back. Counted: it stays stopped until every mod that asked takes it back. A setting stood down reads as
     * if the player had set it the way Slim's Endgame does nothing. SE_ERR_ARG: not a name it knows */
    int (*stand_down)(const char* what, int down);
    int (*is_down)(const char* what); /* how many asks stand now (0 none); SE_ERR_ARG unknown */

    /* --- changing its numbers -------------------------------------------------------------------------- */
    int (*filter)(int what, se_filter_fn fn, void* user);   /* SE_ERR_FULL past 8 on one number */
    int (*unfilter)(int what, se_filter_fn fn, void* user); /* the same fn and user */

    /* --- hearing what it does ---------------------------------------------------------------------------- */
    int (*listen)(se_event_fn fn, void* user);   /* every SE_EVENT_*. SE_ERR_FULL past 16 */
    int (*unlisten)(se_event_fn fn, void* user);
} se_api;

#define SE_API_HAS(t, field) ((t) && (t)->size >= offsetof(se_api, field) + sizeof((t)->field) && (t)->field)

/* The tiers' names, 1 Hyper ... 15 Singularity (0 and past 15: NULL) */
static inline const char* se_tier_name(int tier) {
    static const char* const N[15] = {"Hyper", "Seraph", "Quantum", "Experimental", "Carbonox", "Carbonox II", "Carbonox III",
                                      "Carbonox IV", "Carbonox V", "Carbonox VI", "Carbonox VII", "Carbonox VIII",
                                      "Carbonox IX", "Carbonox X", "Singularity"};
    return tier >= 1 && tier <= 15 ? N[tier - 1] : NULL;
}

#ifdef OPENRAC_MOD_H
/* NULL without Slim's Endgame (or with one older than 1.1.1, or an OpenRAC older than 1.42) */
static inline const se_api* se_api_find(const openrac_api* api, openrac_mod* mod) {
    openrac_service found;
    if (!api || api->api_minor < 42 || api->size < offsetof(openrac_api, service_find) + sizeof(void*) || !api->service_find)
        return NULL;
    found.size = sizeof found;
    if (api->service_find(mod, SE_API_SERVICE, SE_API_VERSION, &found) != OPENRAC_OK || !found.table) return NULL;
    return (const se_api*)found.table;
}
#endif

#endif /* SLIMS_ENDGAME_API_H */
