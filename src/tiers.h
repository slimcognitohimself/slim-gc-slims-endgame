/* Hyper tiers (included by platinum_weapons.c): the user's progression past Ultra, Challenge Mode 2 on.
 *
 * Each of the 24 weapons (TW, tiers_data.h, from the user's sheet) climbs Hyper (bought), Seraph (XP),
 * Quantum (bought), Experimental (XP), Carbonox (bought at the Carbonox vendor on Yeedil), Carbonox II,
 * III, IV and X (XP). A tier is the mod's, per save (the book tiers.bin, by the save's clock, as
 * Platinum's bits): no game version changes. Hyper needs the weapon at Ultra (Mega for the Gadgetron
 * weapons, its first version for the Zodiac and RYNO II, its second for the Black Sheepinator and the
 * Clank Shocker) and Platinum (Gold for the Gadgetron weapons; neither for the Zodiac, RYNO II, Clank
 * Shocker). While a weapon has a tier its row (the one it is at) carries the tier's damage (+0x70
 * direct, +0x74 splash) and max ammo (+0x8E), so every hit the game makes is the tier's; the row's own
 * values (BASE, the same on all three discs) come back without one. Damage: a set figure, or the tier
 * before plus a share of the Ultra figure (rounded up; the Platinum Vaporizer's +25% counted in the
 * Ultra figure). Names "Platinum Hyper Tetrabomb Gun" ... "Carbonox X Tetrabomb Gun"; icon colours per
 * tier; Carbonox X wears obsidian (a tint, #242A28) over Platinum and Gold, a toggle per weapon. */
#include "tiers_data.h"

#define HYPER_CM 2    /* Challenge Mode runs done (save progress +0x12) for Hyper in the vendors */
#define QUANTUM_CM 3  /* ... for Quantum */
#define CARBONOX_CM 3 /* the user (17 Dec): Carbonox from Challenge Mode 3 on, 4 a run (was 2) */
#define CARBONOX_RUN 4 /* Carbonox upgrades a Challenge Mode run */
#define OBSIDIAN_RGB 0x002D3331u /* Carbonox X, a step up from #242A28 (the Carbonox tiers evenly spaced) */
#define CARBONOX_PAINT 0x008A8C7Eu /* 0.0.29: the weapons painted the user's Carbonox pictures' grey (their mean 69, 70, 63 at the paint's brightness) */

/* 0.0.64 (the user, 17 Dec): the old Carbonox X is Carbonox V, then VI to X and Singularity */
static const char* const TIER_WORD[TIERS] = {"Hyper", "Seraph", "Quantum", "Experimental", "Carbonox", "Carbonox II",
                                             "Carbonox III", "Carbonox IV", "Carbonox V", "Carbonox VI", "Carbonox VII",
                                             "Carbonox VIII", "Carbonox IX", "Carbonox X", "Singularity"};
/* 0.0.64 (the user, 17 Dec): each tier 10% more damage than the one before it, compounding (1.1 to the power of
 * the tier: Hyper x1.1 ... Carbonox X x3.80, Singularity x4.18), over each weapon's own tier figures */
static const float COMPOUND[TIERS] = {1.1f, 1.21f, 1.331f, 1.4641f, 1.61051f, 1.771561f, 1.9487171f, 2.14358881f,
                                      2.357947691f, 2.5937424601f, 2.85311670611f, 3.138428376721f, 3.4522712143931f,
                                      3.79749833583241f, 4.177248169415651f};
/* 0.0.64-1.0.4 (the user, 17 Dec): the highest tier a weapon can reach by XP in a run: Carbonox II until Challenge Mode 5,
 * then one more each run (Carbonox III in CM5 ... Singularity from CM13). At it, its XP bar is held. */
static int cycle(void);
static int tier_cap(void) { return TIERS; } /* 1.0.5 (the user, 28 Dec): no cap by run; the purchases keep theirs (tier_for_sale) */
/* Each weapon's row at the tiers' start: direct, splash, max ammo (exe table rows 80 ... 72, all discs) */
static const float BASE[TIER_WEAPONS][3] = {
    {8, 0, 500}, {0, 250, 30}, {8, 0, 70}, {24, 0, 50}, {80, 0, 20}, {18, 0, 50}, {40, 0, 60}, {8, 50, 40},
    {24, 0, 400}, {50, 15, 60}, {60, 0, 60}, {50, 40, 50}, {100, 0, 25}, {100, 0, 24}, {64, 200, 15}, {20, 0, 400},
    {20, 0, 60}, {30, 0, 0}, {60, 0, 30}, {60, 0, 30}, {100, 10, 100}, {100, 0, 4}, {20, 0, 30}, {0, 0, 0}};

static uint8_t g_tier[ITEM_COUNT]; /* 0 none, 1 Hyper ... 9 Carbonox V (0.0.63's Carbonox X) ... 15 Singularity */
static int32_t g_txp[ITEM_COUNT];  /* XP toward the next tier (pass 2) */
static int16_t g_cbx_cycle;        /* the run the Carbonox count is of (0-255: its record's low byte) */
static int g_lvup_item = -1, g_lvup_until; /* 0.0.63: a tier reached by XP: its level-up popup's line (tier_text) */
static int g_now;
static uint8_t g_ngpp_asked;       /* 0.0.61: NG++'s refund asked on this save (the record's byte TREC - 2, bit 7; ngpp.h) */
static void ngpp_feed(int item, uint32_t exp_at, int32_t goal);
static uint8_t g_dhold;             /* 0.0.60: the run whose difficulty is held, + 1 (0 none); the record's byte TREC - 3 */
static uint8_t g_cbx_n;            /* Carbonox upgrades bought in it */
static uint32_t g_tier_row[ITEM_COUNT]; /* the row carrying a tier's figures, 0 none */
static int32_t g_goal_base[ITEM_COUNT];  /* that row's own experience goal (+0x6C), as the level brought it */
static uint64_t g_obs_off;          /* Carbonox X look turned off, by item */
static uint8_t g_mode; /* the save's difficulty (Slim's Endgame): 0 not chosen yet, 1 Casual, 2 Hardcore */
static uint8_t g_ship_matte; /* bit 7 of the record's last byte: 0.0.37-0.0.58's Ship Shine (moved to Model Swap
                              * Framework 2.3.2 in 0.0.59), kept as it was read */
static uint8_t g_arena_first; /* arena bosses' first kills paid: 1 Chainblade, 2 B2 Brawler, 4 Arachnoid, 8 Megapede; 16 HELP_MINING */
#define HELP_MINING 16u /* the Mining Vehicle's help line played (cut in 0.0.94: _project/Slim Endgame Cut; the bit stays reserved) */

static int tw_of(int item) {
    int i;
    for (i = 0; i < TIER_WEAPONS; i++) if (TW[i].item == item) return i;
    return -1;
}
/* The Challenge Mode count, as the save slots show it (the R icon): the game's own byte at progress +0x12,
 * 1 added by level_restart_keep_progress (func_002DE990) as a Challenge Mode starts; 0 the first run.
 * (To 0.12.4 two bytes were read there, as NG++ did.) */
static int cycle(void) { return rd8(R(D->progress) + 0x12u); }
/* At the version the tiers start from, and Platinum / Gold where it applies. */
static int tier_base(int item) {
    int v;
    if (item <= 0 || item >= ITEM_COUNT || tw_of(item) < 0 || !owns(item)) return 0;
    v = rd8(row_of(item) + ROW_VERSION);
    if (item == 43 || item == 44) return 1;
    if (item == 9) return v >= 1;
    if (!(g_platinum & bit(item))) return 0;
    if (item == 16 || IS_GOLD(item)) return v >= 1;
    return v == 3;
}
static int tiered(int item) { return item > 0 && item < ITEM_COUNT && g_tier[item] && tier_base(item); }

/* The tier's damage (k: 0 Hyper ... 14 Singularity), as the game's hit should carry it. 0.0.64: the Platinum
 * Vaporizer's +25% is gone (the user: moved into its Hyper tier as flat damage), so its tiers carry what they
 * landed with it (counted from its Platinum figure, 100) as their own; then the compounding 10% a tier. */
#define WALLOPER_HYPER 60.0f
static void tier_damage(int w, int k, float* d, float* s) {
    const tier_row* t = TW[w].t;
    float pf = TW[w].item == 23 ? 1.25f : 1.0f, bd = BASE[w][0] * pf, bs = BASE[w][1] * pf;
    int j;
    *d = BASE[w][0], *s = BASE[w][1];
    if (t[k].kind == 1) {
        *d = (float)t[k].a;
        *s = t[k].b >= 0 ? (float)t[k].b : (BASE[w][0] > 0.0f ? BASE[w][1] * (float)t[k].a / BASE[w][0] : BASE[w][1]);
    } else if (t[k].kind == 2) {
        float x = bd, y = bs;
        for (j = 0; j <= k; j++) {
            x += bd * (float)t[j].a / 100.0f, y += bs * (float)t[j].a / 100.0f;
            if (x != (float)(int)x) x = (float)((int)x + 1); /* rounded up */
            if (y != (float)(int)y) y = (float)((int)y + 1);
        }
        *d = x, *s = y;
    }
    if (t[k].kind == 1 || t[k].kind == 2) *d *= COMPOUND[k], *s *= COMPOUND[k];
    if (TW[w].item == 53) { /* 1.0.3 (the user, 28 Dec): the Walloper's Hyper is 60, each tier on adds its step
                             * (a% of 60, rounded up) and 10% more, compounding, from there (Seraph x1.1 ...) */
        float x = WALLOPER_HYPER;
        for (j = 1; j <= k; j++) {
            x += WALLOPER_HYPER * (float)t[j].a / 100.0f;
            if (x != (float)(int)x) x = (float)((int)x + 1);
        }
        *d = k ? x * COMPOUND[k - 1] : x, *s = 0.0f;
    }
}
static void tier_name(int item, char* b, int max) {
    int w = tw_of(item), n = 0, t = g_tier[item];
    const char* c;
    if (w < 0 || !t) { b[0] = 0; return; }
    if (t < 9 && item != 43 && item != 44 && item != 9) /* "Platinum" before Hyper to Carbonox IV (Carbonox V on, as the old X, stands alone) */
        for (c = IS_GOLD(item) ? "Gold " : "Platinum "; *c && n < max - 1; c++) b[n++] = *c;
    for (c = TIER_WORD[t - 1]; *c && n < max - 1; c++) b[n++] = *c;
    if (n < max - 1) b[n++] = ' ';
    for (c = TW[w].name; *c && n < max - 1; c++) b[n++] = *c;
    b[n] = 0;
}
static uint32_t tier_icon(int item) { /* 0x00BBGGRR */
    uint32_t c = TIER_RGB[g_tier[item] - 1];
    return (c & 0xFFu) << 16 | (c & 0xFF00u) | (c >> 16 & 0xFFu);
}
static int obsidian(int item) { return tiered(item) && g_tier[item] >= 5 && !(g_obs_off & bit(item)); } /* 0.0.29: from Carbonox (the user), was Carbonox X only */

/* Tiers reached by experience: Hyper to Seraph, Quantum to Experimental, Carbonox to Singularity. */
static int xp_step(int t) { return t == 1 || t == 3 || (t >= 5 && t < TIERS); }

/* 0.0.63: the level's own copy of the weapon table. The shared level code reads its weapons' figures
 * from it (g_weapon_l00_table, D_L00_00262570 in level 0's layout; Maktar's at 0x264A70: the
 * Vaporizer's bolt takes its damage from +0x70 there, vaporizer_bolt_test_hit), not from the
 * executable's (g_table), which is all 0.0.62 wrote: a Seraph Vaporizer hit for its Ultra's 80.
 * Found once a level by its rows 1-24 (the bytes before +0x6C, which the mod never writes) equal to
 * the executable's; every write to a row is made in both. */
static int sappend(char* b, int n, int max, const char* s);
static uint32_t g_ltable;
static int g_ltable_level = -2;
static uint32_t ltable(void) {
    int level = g_api->loaded_level();
    uint32_t a;
    static int tries, last_try;
    if (level == g_ltable_level && (g_ltable || tries >= 10 || g_now - last_try < 300)) return g_ltable;
    if (level != g_ltable_level) tries = 0;
    g_ltable_level = level, g_ltable = 0, last_try = g_now, tries++; /* not found yet: again every 5 s, 10 times */
    if (level < 0 || !g_table) return 0;
    for (a = 0x200000u; a < 0x320000u && !g_ltable; a += 4u) {
        int r, k, same = 1;
        if (a == g_table || rd32(a + ROW_BYTES) != rd32(g_table + ROW_BYTES) || rd32(a + ROW_BYTES + 8u) != rd32(g_table + ROW_BYTES + 8u)) continue;
        for (r = 1; r <= 24 && same; r++)
            for (k = 0; k < 0x6C && same; k += 4)
                same = rd32(a + (uint32_t)r * ROW_BYTES + (uint32_t)k) == rd32(g_table + (uint32_t)r * ROW_BYTES + (uint32_t)k);
        if (same) g_ltable = a;
    }
    {
        char b[80];
        int n = 0;
        n = sappend(b, n, sizeof b, g_ltable ? "weapon table: the level's own copy at " : "weapon table: no level copy found");
        b[n] = 0;
        if (g_ltable) put_hex(b, &n, g_ltable), b[n] = 0;
        if (g_ltable || tries == 10) log_(b, 0);
    }
    return g_ltable;
}
static uint32_t lrow(uint32_t r) { uint32_t l = ltable(); return l && r >= g_table ? l + (r - g_table) : 0; }
static void row_wf(uint32_t r, uint32_t off, float v) { uint32_t l = lrow(r); wrf(r + off, v); if (l) wrf(l + off, v); }
static void row_w16(uint32_t r, uint32_t off, uint16_t v) { uint32_t l = lrow(r); wr16(r + off, v); if (l) wr16(l + off, v); }
static void row_w32(uint32_t r, uint32_t off, uint32_t v) { uint32_t l = lrow(r); wr32(r + off, v); if (l) wr32(l + off, v); }

/* Each tick: the rows of tiered weapons carry their tier; others get their own figures back. */
static void tiers_rows(void) {
    int w;
    if (!g_table) return;
    for (w = 0; w < TIER_WEAPONS; w++) {
        int item = TW[w].item, on = tiered(item), k = g_tier[item] - 1;
        uint32_t row = row_of(item);
        if (g_tier_row[item] && (!on || g_tier_row[item] != row)) { /* back to the row's own */
            uint32_t r = g_tier_row[item];
            if (BASE[w][0] > 0.0f || BASE[w][1] > 0.0f) row_wf(r, 0x70, BASE[w][0]), row_wf(r, 0x74, BASE[w][1]);
            if (BASE[w][2] > 0.0f) row_w16(r, 0x8E, (uint16_t)BASE[w][2]);
            row_w32(r, 0x6C, (uint32_t)g_goal_base[item]);
            g_tier_row[item] = 0;
        }
        if (!on) continue;
        if (TW[w].t[k].kind == 1 || TW[w].t[k].kind == 2) {
            float d, s;
            tier_damage(w, k, &d, &s);
            row_wf(row, 0x70, d), row_wf(row, 0x74, s);
        }
        if (BASE[w][2] > 0.0f && TW[w].t[k].ammo > 0) row_w16(row, 0x8E, (uint16_t)TW[w].t[k].ammo);
        if (g_tier_row[item] != row) g_goal_base[item] = (int32_t)rd32(row + 0x6C);
        /* the experience bar fills toward the tier's goal (the game's own goal when the next is bought) */
        row_w32(row, 0x6C, (uint32_t)(TW[w].t[k].xp > 0 && xp_step(g_tier[item]) ? TW[w].t[k].xp : g_goal_base[item]));
        g_tier_row[item] = row;
    }
}

/* --- what the vendors sell --------------------------------------------------------------------- */
/* The next tier bought at a vendor: Hyper and Quantum at the weapon vendors, Carbonox at the Carbonox
 * vendor; 0 none. */
static int tier_for_sale(int item, int carbonox) {
    int w = tw_of(item), t;
    if (w < 0 || !tier_base(item)) return 0;
    t = g_tier[item];
    if (carbonox) {
        if (g_cbx_cycle != cycle()) g_cbx_cycle = (int16_t)cycle(), g_cbx_n = 0;
        return t == 4 && cycle() >= CARBONOX_CM && g_cbx_n < CARBONOX_RUN ? 5 : 0;
    }
    if (t == 0 && cycle() >= HYPER_CM) return 1;
    if (t == 2 && cycle() >= QUANTUM_CM) return 3;
    return 0;
}
static int32_t tier_cost(int item, int tier) { int w = tw_of(item); return w >= 0 && tier > 0 ? TW[w].t[tier - 1].cost : 0; }

/* --- the book of tiers (tiers.bin), as the Platinum bits' --------------------------------------- */
#define TBOOK_MAX 64
/* 0.0.55: 4 more bytes before the last 4 (the Maktar mod challenges' wins, g_mk_wins), in tiers2.bin;
 * a book of the old size (tiers.bin, left as it was) is read and widened when there is no tiers2.bin. */
static int sappend(char* b, int n, int max, const char* s);
#define TREC_OLD (8 + TIER_WEAPONS + 4 * TIER_WEAPONS + 4)
#define TREC (TREC_OLD + 4)
/* 0.0.64: 32 more bytes after TREC for the launcher's save editor (openrac-mod.json "save_data"): at TREC + w each
 * weapon's Platinum/Gold flag (TW order, 1 on) as the editor shows and sets it, at TREC + 24 the same flags as the
 * mod last wrote them (bit w, 3 bytes). A flag that differs from what the mod wrote was set in the editor, and the
 * save takes it. The book is tiers.txt in the editor's layout ("clock-hex": a line a save, its clock's 8 bytes and
 * then the record's TREC2 - 8 as hex); tiers2.bin / tiers.bin (0.0.63 and before) are read when there is none. */
/* 0.0.73: 16 more for the Mega space weapons (space.h): at TSPACE + w each one's tier (0 none, 1 Mega ... 6
 * Experimental), + 5 + w its kills toward the next, + 10 bit 0 the Carbonox Starship Power Core, + 11 + w the run a
 * level-up was stored in, + 1 (0 none). A shorter line (0.0.72 and before) reads them as 0; the book is written
 * again at its full length as it is read, so the save editor (its "size") finds every line. */
#define TSPACE (TREC + 32)
#define TREC2 (TREC + 48)
#define TPLAT TREC
#define TPLAT_SEEN (TREC + TIER_WEAPONS)
#define SW_N 5
static uint8_t g_sw_tier[SW_N], g_sw_kills[SW_N], g_sw_store[SW_N], g_power_core;
/* 0.0.74: TSPACE + 10 bit 1, a save's Maktar arena first-kill pays given back once (endgame.h arena_tick:
 * before 0.0.74 they could be spent at Maktar's load, with no fight) */
static uint8_t g_arena_rearmed;
/* 0.0.84: TSPACE + 10 bits 2-3 Hardcore Deathless (1 on, 2 lost to a death), bits 4-5 the rewards' tags (bit 4
 * Hardcore Beaten, bit 5 Deathless Beaten: runstats.h) */
static uint8_t g_deathless, g_tags; /* 0.0.94: g_deathless 3, Hardcore from part way through the run (no rewards) */
/* 0.0.94 (the user, 23 Dec: the difficulty check should come back when a new version of the mod is installed): at
 * TREC + 27 (u16; TREC + 27..31 were unused, the save editor's fields end at TREC + 23) the version the save's
 * difficulty was last asked in (se_ver(); 0 never). A save asked in another version is asked again, once. */
#define TASKED (TREC + 27)
static uint16_t g_asked_ver;
static void rs_clock(int how, const uint8_t* clock, int zero);
static void rk_clock(int how, const uint8_t* clock, int zero);
static void rs_award(void);
#define MK_MAX 4
static uint8_t g_mk_wins[MK_MAX];
static uint8_t g_tbook[TBOOK_MAX][TREC2];
static int g_tbook_n, g_tbook_read;
static uint8_t g_tcarry[TREC2];
static char g_tbook_path[512]; /* the data folder, '/' at the end */
static char g_ttext[TBOOK_MAX * (TREC2 * 2 + 4) + 256];
static char g_tread[262144];
static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
static FILE* tbook_open(const char* name, const char* mode, int carried) {
    char p[560];
    int n;
    if (!g_tbook_path[0]) {
        const char* dir = g_api->data_dir ? g_api->data_dir(g_mod) : 0;
        int k = 0;
        if (!dir) return 0;
        while (*dir && k < 480) g_tbook_path[k++] = *dir++;
        g_tbook_path[k++] = '/', g_tbook_path[k] = 0;
    }
    n = sappend(p, 0, 540, g_tbook_path), n = sappend(p, n, 540, name), p[n] = 0;
    return carried ? open_carried(p, mode) : fopen(p, mode);
}
/* a record (clock + TREC2 - 8 bytes) as the book keeps it: the newest last, one a clock */
static void tbook_put(const uint8_t* rec) {
    int i, k;
    for (i = 0; i < g_tbook_n; i++) {
        for (k = 0; k < 8 && g_tbook[i][k] == rec[k]; k++) {}
        if (k == 8) break;
    }
    if (i == g_tbook_n && g_tbook_n == TBOOK_MAX) i = 0; /* full: the oldest goes */
    if (i < g_tbook_n) {
        for (k = i + 1; k < g_tbook_n; k++) copy_bytes(g_tbook[k - 1], g_tbook[k], TREC2);
        g_tbook_n--;
    }
    copy_bytes(g_tbook[g_tbook_n++], rec, TREC2);
}
static void tbook_file(int write) {
    FILE* f;
    int i, k;
    if (write) {
        int n = 0;
        static const char HEX[] = "0123456789abcdef";
        for (i = 0; i < g_tbook_n; i++) {
            for (k = 0; k < TREC2; k++) {
                if (k == 8) g_ttext[n++] = ' ';
                g_ttext[n++] = HEX[g_tbook[i][k] >> 4], g_ttext[n++] = HEX[g_tbook[i][k] & 15];
            }
            g_ttext[n++] = '\n';
        }
        if (!(f = tbook_open("tiers.txt", "wb", 0))) { log_("cannot write the book of tiers", 0); return; }
        fwrite(g_ttext, 1, (size_t)n, f);
        fclose(f);
        return;
    }
    g_tbook_n = 0;
    if ((f = tbook_open("tiers.txt", "rb", 0)) != 0) { /* the editor's layout (0.0.64) */
        int len = (int)fread(g_tread, 1, sizeof g_tread - 1, f), at = 0, short_lines = 0;
        fclose(f);
        while (at < len) {
            uint8_t rec[TREC2];
            int end = at, ok = 1, digits;
            while (end < len && g_tread[end] != '\n' && g_tread[end] != '\r') end++;
            for (k = 0; k < TREC2; k++) rec[k] = 0;
            for (k = 0; k < 8 && ok; k++) {
                int h = at + 2 * k < end ? hexv(g_tread[at + 2 * k]) : -1, l = at + 2 * k + 1 < end ? hexv(g_tread[at + 2 * k + 1]) : -1;
                ok = h >= 0 && l >= 0, rec[k] = (uint8_t)(h << 4 | l);
            }
            ok = ok && at + 16 < end && g_tread[at + 16] == ' ';
            for (digits = 0; ok && at + 17 + digits < end && hexv(g_tread[at + 17 + digits]) >= 0; digits++) {}
            if (ok && digits >= 2 * (TREC - 8)) { /* a record (a shorter one isn't the mod's) */
                for (k = 8; k < TREC2 && 2 * (k - 8) + 1 < digits; k++)
                    rec[k] = (uint8_t)(hexv(g_tread[at + 17 + 2 * (k - 8)]) << 4 | hexv(g_tread[at + 18 + 2 * (k - 8)]));
                short_lines += digits < 2 * (TREC2 - 8);
                tbook_put(rec);
            }
            at = end;
            while (at < len && (g_tread[at] == '\n' || g_tread[at] == '\r')) at++;
        }
        if (short_lines) { tbook_file(1); log_("book of tiers: older records widened for the Mega space weapons", 0); }
        return;
    }
    /* 0.0.63 and before: tiers2.bin (TREC a record), else tiers.bin (TREC_OLD), Platinum Weapons' when not ours */
    if ((f = tbook_open("tiers2.bin", "rb", 1)) != 0) {
        for (i = 0; i < TBOOK_MAX && fread(g_tbook[i], TREC, 1, f) == 1; i++)
            for (k = TREC; k < TREC2; k++) g_tbook[i][k] = 0;
        g_tbook_n = i;
        fclose(f);
        log_("book of tiers: tiers2.bin read (tiers.txt is written from now on)", 0);
        return;
    }
    if ((f = tbook_open("tiers.bin", "rb", 1)) != 0) {
        for (i = 0; i < TBOOK_MAX && fread(g_tbook[i], TREC_OLD, 1, f) == 1; i++) {
            for (k = 0; k < 4; k++) g_tbook[i][TREC - 1 - k] = g_tbook[i][TREC_OLD - 1 - k];
            for (k = 0; k < 4; k++) g_tbook[i][TREC_OLD - 4 + k] = 0;
            for (k = TREC; k < TREC2; k++) g_tbook[i][k] = 0;
        }
        g_tbook_n = i;
        fclose(f);
    }
}
static int plat_able(int item) { return item != 43 && item != 44 && item != 9; } /* tiers need Platinum or Gold */
static void tiers_pack(uint8_t* r) {
    int w, k;
    for (w = 0; w < TIER_WEAPONS; w++) {
        int item = TW[w].item;
        r[8 + w] = g_tier[item];
        for (k = 0; k < 4; k++) r[8 + TIER_WEAPONS + 4 * w + k] = (uint8_t)((uint32_t)g_txp[item] >> (8 * k));
    }
    for (k = 0; k < MK_MAX; k++) r[TREC - 8 + k] = g_mk_wins[k];
    r[TREC - 4] = (uint8_t)g_cbx_cycle, r[TREC - 3] = g_dhold, r[TREC - 2] = (uint8_t)((g_cbx_n & 0x7F) | (g_ngpp_asked ? 0x80 : 0)), r[TREC - 1] = (uint8_t)(g_mode | (g_arena_first & 31) << 2 | (g_ship_matte & 1) << 7);
    for (k = TREC; k < TREC2; k++) r[k] = 0;
    for (w = 0; w < SW_N; w++) /* 0.0.73: the Mega space weapons (space.h) */
        r[TSPACE + w] = g_sw_tier[w], r[TSPACE + 5 + w] = g_sw_kills[w], r[TSPACE + 11 + w] = g_sw_store[w];
    r[TSPACE + 10] = (uint8_t)((g_power_core & 1) | (g_arena_rearmed & 1) << 1 | (g_deathless & 3) << 2 | (g_tags & 3) << 4);
    r[TASKED] = (uint8_t)g_asked_ver, r[TASKED + 1] = (uint8_t)(g_asked_ver >> 8);
    for (w = 0; w < TIER_WEAPONS; w++) { /* 0.0.64: Platinum/Gold for the save editor, and as written */
        int on = plat_able(TW[w].item) && (g_platinum & bit(TW[w].item)) != 0;
        r[TPLAT + w] = (uint8_t)on;
        if (on) r[TPLAT_SEEN + w / 8] |= (uint8_t)(1u << (w % 8));
    }
}
static void tiers_unpack(const uint8_t* r) {
    int w, k;
    for (w = 0; w < TIER_WEAPONS; w++) {
        int item = TW[w].item;
        uint32_t x = 0;
        g_tier[item] = r ? (r[8 + w] > TIERS ? TIERS : r[8 + w]) : 0;
        for (k = 0; k < 4 && r; k++) x |= (uint32_t)r[8 + TIER_WEAPONS + 4 * w + k] << (8 * k);
        g_txp[item] = (int32_t)x;
    }
    for (k = 0; k < MK_MAX; k++) g_mk_wins[k] = r ? r[TREC - 8 + k] : 0;
    g_cbx_cycle = r ? (int16_t)r[TREC - 4] : 0, g_dhold = r ? r[TREC - 3] : 0, g_cbx_n = r ? r[TREC - 2] & 0x7F : 0, g_ngpp_asked = r ? r[TREC - 2] >> 7 : 0;
    g_mode = r && (r[TREC - 1] & 3) <= 2 ? r[TREC - 1] & 3 : 0;
    g_arena_first = r ? (uint8_t)(r[TREC - 1] >> 2 & 31) : 0;
    g_ship_matte = r ? (uint8_t)(r[TREC - 1] >> 7 & 1) : 0;
    for (w = 0; w < SW_N; w++) {
        g_sw_tier[w] = r ? (r[TSPACE + w] > 6 ? 6 : r[TSPACE + w]) : 0;
        g_sw_kills[w] = r ? r[TSPACE + 5 + w] : 0, g_sw_store[w] = r ? r[TSPACE + 11 + w] : 0;
    }
    g_power_core = r ? r[TSPACE + 10] & 1 : 0;
    g_arena_rearmed = r ? r[TSPACE + 10] >> 1 & 1 : 1;
    g_deathless = r ? r[TSPACE + 10] >> 2 & 3 : 0, g_tags = r ? r[TSPACE + 10] >> 4 & 3 : 0;
    g_asked_ver = r ? (uint16_t)(r[TASKED] | r[TASKED + 1] << 8) : 0;
    if (!g_arena_rearmed) {
        if (g_arena_first & 3) log_("Maktar arena: Chainblade's and the B2 Brawler's first-kill XP given back to this save", 0);
        g_arena_first &= (uint8_t)~3u, g_arena_rearmed = 1;
    }
    if (r) { /* 0.0.64: a Platinum/Gold flag the save editor changed (it differs from the one the mod wrote) */
        int edits = 0;
        for (w = 0; w < TIER_WEAPONS; w++) {
            int item = TW[w].item, shown = r[TPLAT + w] != 0, wrote = (r[TPLAT_SEEN + w / 8] >> (w % 8)) & 1;
            if (!plat_able(item) || shown == wrote) continue;
            if (shown) g_platinum |= bit(item);
            else g_platinum &= ~bit(item);
            edits++;
        }
        if (edits) log_("save editor: Platinum/Gold changed on this save's weapons", 0);
    }
}
static int tbook_find(const uint8_t* clock) {
    int i, k;
    for (i = g_tbook_n - 1; i >= 0; i--) {
        for (k = 0; k < 8 && g_tbook[i][k] == clock[k]; k++) {}
        if (k == 8) return i;
    }
    return -1;
}
static void tbook_read(void) { if (!g_tbook_read) g_tbook_read = 1, tbook_file(0); }
static int tiers_any(void) {
    int w, any = 0;
    for (w = 0; w < TIER_WEAPONS; w++) any |= g_tier[TW[w].item] || g_txp[TW[w].item];
    for (w = 0; w < MK_MAX; w++) any |= g_mk_wins[w];
    for (w = 0; w < SW_N; w++) any |= g_sw_tier[w] | g_sw_kills[w] | g_sw_store[w];
    any |= g_power_core;
    return any || g_cbx_n || g_mode || g_arena_first || g_ship_matte || g_dhold || g_ngpp_asked || g_deathless || g_tags || g_asked_ver;
}
/* After the clock moved (watch_clock's cases): 0 the title / a new game (kept aside), 1 a save the book
 * has, 2 the same game saved, 3 kept from the last game (challenge mode), 4 none. */
static void tiers_cap_reset(void);
static void tiers_clock(int how, const uint8_t* clock, int zero) {
    uint8_t rec[TREC2];
    int i, k;
    tiers_cap_reset(); /* 0.0.64: another save's (or the same one saved): its held XP taken afresh */
    rs_clock(how, clock, zero); /* 0.0.84: the playthrough's stats (runstats.h) */
    rk_clock(how, clock, zero); /* 1.0.3: this run's kills (runkills.h) */
    tbook_read();
    if (how == 0) { tiers_pack(g_tcarry); tiers_unpack(0); }
    else if (how == 1) { i = tbook_find(clock); tiers_unpack(i >= 0 ? g_tbook[i] : 0); }
    else if (how == 3) tiers_unpack(g_tcarry), rs_award(); /* 0.0.84: the rewards' tags on a Challenge Mode save */
    else if (how == 4) tiers_unpack(0);
    if (zero) return;
    /* kept under the clock */
    tiers_pack(rec);
    for (k = 0; k < 8; k++) rec[k] = clock[k];
    i = tbook_find(clock);
    if (i < 0 && !tiers_any()) return;
    if (i >= 0) {
        for (k = 8; k < TREC2 && g_tbook[i][k] == rec[k]; k++) {}
        if (k == TREC2) return;
    } else {
        if (g_tbook_n == TBOOK_MAX) {
            for (k = 1; k < TBOOK_MAX; k++) copy_bytes(g_tbook[k - 1], g_tbook[k], TREC2);
            g_tbook_n--;
        }
        i = g_tbook_n++;
    }
    copy_bytes(g_tbook[i], rec, TREC2);
    tbook_file(1);
}

/* --- experience (NG++'s way, experience.cpp) ------------------------------------------------------ *
 * The game's own count (g_weaponXp, s32 per item, << 5) keeps adding up at a weapon's last version
 * (its level check skips a last version), and it is the save's: kept with the save, carried into
 * Challenge Mode by the game, back with the save it belongs to. A tier bought starts it at 0; at the
 * tier's goal (the sheet's XP) the weapon takes the next tier as the game's own level-up shows it (in
 * hand the upgrade animation, else the popup and the weapon's name), its count starts again at 0 and
 * its ammo is filled to the new most. Only at its last version (a row with no next). */
static const char* const XP_FN[3][3] = { /* NG++'s (discs.h): host functions by name, any level */
    {"func_00288E18", "func_002B0A18", "func_L00_0037E6A8"}, /* ntsc: banner, message, upgrade_fx */
    {"func_00289840", "func_002B1880", "func_L00_0037FB10"}, /* ntsc2 */
    {"func_00289730", "func_002B1588", "func_L00_003813E0"}, /* pal */
};
typedef int32_t (*banner_fn)(int32_t, int32_t);
typedef void (*two_fn)(int32_t, int32_t);
static void tier_ammo(int item) {
    int w = tw_of(item);
    if (w >= 0 && BASE[w][2] > 0.0f && TW[w].t[g_tier[item] - 1].ammo > 0)
        wr32(D->ammo + 4u * (uint32_t)item, (uint32_t)TW[w].t[g_tier[item] - 1].ammo);
}
static uint8_t g_cap_on[ITEM_COUNT];   /* 0.0.64: the weapon's XP held at this run's tier cap (tier_cap) */
static int32_t g_cap_hold[ITEM_COUNT]; /* ... at this count; a new save or level takes it afresh */
static void tiers_cap_reset(void) { int i; for (i = 0; i < ITEM_COUNT; i++) g_cap_on[i] = 0; }
static void tiers_xp(void) {
    int w, held = (int32_t)rd32(D->hero + 0x1248u);
    uint32_t exp = R(D->exp);
    if (!g_table || (int32_t)rd32(R(D->game_mode)) != 0) return;
    for (w = 0; w < TIER_WEAPONS; w++) {
        int item = TW[w].item, t = g_tier[item];
        uint32_t row;
        int32_t goal;
        if (!tiered(item) || !xp_step(t)) continue;
        row = row_of(item);
        if ((int16_t)rd16(row + 0x4A) != 0) continue; /* not at its last version: the game's own levels */
        goal = TW[w].t[t - 1].xp;
        if (t >= tier_cap()) { /* 0.0.64: at this run's cap, its XP bar held where it is until the cap lifts */
            int32_t now = (int32_t)rd32(exp + 4u * (uint32_t)item);
            if (!g_cap_on[item] || now < g_cap_hold[item]) g_cap_on[item] = 1, g_cap_hold[item] = now;
            else if (now > g_cap_hold[item]) wr32(exp + 4u * (uint32_t)item, (uint32_t)g_cap_hold[item]);
            continue;
        }
        g_cap_on[item] = 0;
        if (goal > 0) ngpp_feed(item, exp + 4u * (uint32_t)item, goal); /* 0.0.61: NG++'s XP kept for it */
        if (goal <= 0 || ((int32_t)rd32(exp + 4u * (uint32_t)item) >> 5) < goal) continue;
        /* 0.0.63: only in hand, when he can play the level-up (its animation, sound and line, the user: a
         * tier reached out of hand, as by a refunded NG++ pool, had none); it waits until then. 1.0.3: never for
         * the Clank Shocker, which is never in his hand (Clank fires it), so it stayed at Hyper with a full bar:
         * its tiers come at once, with the game's banner and message */
        if (item != 9 && (item != held || !rd32(D->hero + 0x340u))) continue;
        g_tier[item] = (uint8_t)(t + 1);
        wr32(exp + 4u * (uint32_t)item, 0);
        tier_ammo(item);
        se_event(SE_EVENT_TIER, item, t + 1);
        {
            const char* const* f = XP_FN[D - DISCS];
            two_fn fx = (two_fn)g_api->function(f[2]);
            banner_fn banner = (banner_fn)g_api->function(f[0]);
            two_fn message = (two_fn)g_api->function(f[1]);
            g_lvup_item = item, g_lvup_until = g_now + 900; /* its popup's line names the tier (tier_text) */
            if (item == held && fx) fx(item, rd8(g_slot + (uint32_t)item));
            else if (banner && message) banner(0x9AA, 1), message((int16_t)rd16(row + 0x48), -1);
        }
        {
            char b[80];
            tier_name(item, b, sizeof b);
            log_("tier reached by experience: ", b);
        }
    }
}
