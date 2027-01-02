/* Slim's Endgame 1.1.1: the service other mods use, "rac2-slims-endgame/api" (the user, 2 Jan: detection and a hand-off
 * of everything the mod does and how, so any modder can work beside it, and override or change what it does). The
 * table and its names: include/slims_endgame_api.h; each feature and how it works: docs/MODDING.md. Both are brought up
 * to date only for a build the user names for a release on GitHub (the user, 2 Jan), not every build.
 *
 * Included by slims_endgame.c last, before openrac_mod_load, which offers the table (OpenRAC 1.42 on) beside the older
 * "rac2-slims-endgame/difficulty" (1.0.30, Model Swap Framework's).
 *   - Stand-down: a feature another mod asks the mod to leave to it. The features with no setting are the SED_ bits
 *     (SE_UP, slims_endgame.c); a setting key stood down reads as the player would set it for the mod to do nothing
 *     (se_setting, used for every setting the mod reads: read_settings runs again on each change). Counted per name.
 *   - Filters: a number the mod is about to use, through each filter added for it in turn (se_filter).
 *   - Events: told to each listener as it happens (se_event; SE_EVENT_HEALTH_MAX from se_tick).
 * Lists are copied before they are called, so a filter or listener may add or remove one. Game thread only. */

static const char* const SED_NAME[SED_COUNT] = {
    "difficulty.enemy_health", "difficulty.enemy_damage", "difficulty.boss_health", "difficulty.prompt", "xp.hardcore",
    "xp.catchup", "xp.run_kills", "health_past_80", "crystals", "tier_outlines", "raritanium_counter", "gold_bolt_lines",
    "run_stats", "shocker_turret", "wrench_catchup", "maktar_challenges"};
static uint8_t g_sed_n[SED_COUNT];
#define SE_KEYS_MAX 32
static struct { char key[40]; uint8_t n; } g_se_key[SE_KEYS_MAX]; /* settings stood down (n 0: a free place) */

static int se_ends(const char* s, const char* end) {
    int a = 0, b = 0;
    while (s[a]) a++;
    while (end[b]) b++;
    return a >= b && same_text(s + a - b, end);
}
static int se_starts(const char* s, const char* const* list, int n, const char* end) { /* one of list + end */
    int i, k;
    for (i = 0; i < n; i++) {
        for (k = 0; list[i][k] && s[k] == list[i][k]; k++) {}
        if (!list[i][k] && same_text(s + k, end)) return 1;
    }
    return 0;
}
/* the keys whose true stops the mod's own (Platinum effects and looks, Gold effects, the Carbonox look) */
static int se_off_key(const char* key) {
    return se_ends(key, "_effects_off") || se_ends(key, "_visuals_off") || se_ends(key, "_gold_off") || se_ends(key, "_obsidian_off");
}
static int se_setting_known(const char* key) {
    static const char* const PLAIN[] = {"blitz_flash_off", "zodiac_flash_off", "hk22_flash_off", "vaporizer_flash_off",
        "nanotech_flash_off", "slim_refund", "raritanium_x3", "hud_edges", "mining_vehicle", "ryno_ricochet",
        "zodiac_real_damage", "zodiac_all_around", "bronze_bolts", "cobalt_bolts", "xp_grelbin_protopets", "xp_slow_weapons",
        "xp_arena_bosses", "xp_snivelak_mech", "xp_barlow", "xp_half_gadgets"};
    static const char* const GOLD[] = {"visibomb", "teslaclaw", "decoy", "bombglove", "walloper"};
    static const char* const OBS[] = {"lancer", "nuke", "multistar", "hk22", "vaporizer", "megaturret", "blitz", "kilonoid",
        "meteor", "bouncer", "megarocket", "plasma", "tetrabomb", "tankbot", "tesla", "teslaclaw", "bombglove", "walloper",
        "visibomb", "decoy", "ryno", "zodiac", "clankshocker", "sheepinator"};
    int i;
    for (i = 0; i < (int)(sizeof PLAIN / sizeof PLAIN[0]); i++)
        if (same_text(key, PLAIN[i])) return 1;
    return se_starts(key, WEAPON_KEYS, 16, "_effects_off") || se_starts(key, WEAPON_KEYS, 16, "_visuals_off") ||
           se_starts(key, GOLD, 5, "_gold_off") || se_starts(key, OBS, 24, "_obsidian_off");
}
static int se_setting(const char* key) {
    int i;
    for (i = 0; i < SE_KEYS_MAX; i++)
        if (g_se_key[i].n && same_text(g_se_key[i].key, key)) return se_off_key(key);
    return g_api->setting_bool(g_mod, key);
}
static void se_say(const char* what, int n) {
    char b[120];
    int k = sappend(b, 0, sizeof b, "another mod: ");
    k = sappend(b, k, sizeof b, what), k = sappend(b, k, sizeof b, n ? " stood down (asks: " : " back to Slim's Endgame (asks: ");
    put_int(b, &k, n), k = sappend(b, k, sizeof b, ")"), b[k] = 0;
    log_(b, 0);
}
static int se_count(uint8_t* n, int down) {
    if (down) {
        if (*n == 255) return SE_ERR_FULL;
        ++*n;
    } else if (*n) --*n;
    return SE_OK;
}
static int se_stand_down(const char* what, int down) {
    int i, free_at = -1, r;
    if (!what || !*what) return SE_ERR_ARG;
    for (i = 0; i < SED_COUNT; i++)
        if (same_text(SED_NAME[i], what)) {
            if ((r = se_count(&g_sed_n[i], down)) != SE_OK) return r;
            g_se_down = g_sed_n[i] ? g_se_down | 1u << i : g_se_down & ~(1u << i);
            se_say(what, g_sed_n[i]);
            return SE_OK;
        }
    if (!se_setting_known(what)) return SE_ERR_ARG;
    for (i = 0; i < SE_KEYS_MAX; i++) {
        if (g_se_key[i].n && same_text(g_se_key[i].key, what)) break;
        if (!g_se_key[i].n && free_at < 0) free_at = i;
    }
    if (i == SE_KEYS_MAX) {
        int k;
        if (!down) return SE_OK;
        if (free_at < 0) return SE_ERR_FULL;
        for (k = 0; what[k] && k < 39; k++) g_se_key[free_at].key[k] = what[k];
        g_se_key[free_at].key[k] = 0, i = free_at;
    }
    if ((r = se_count(&g_se_key[i].n, down)) != SE_OK) return r;
    se_say(what, g_se_key[i].n);
    read_settings(0); /* the settings read again, as when the player changes one */
    return SE_OK;
}
static int se_is_down(const char* what) {
    int i;
    if (!what || !*what) return SE_ERR_ARG;
    for (i = 0; i < SED_COUNT; i++)
        if (same_text(SED_NAME[i], what)) return g_sed_n[i];
    if (!se_setting_known(what)) return SE_ERR_ARG;
    for (i = 0; i < SE_KEYS_MAX; i++)
        if (g_se_key[i].n && same_text(g_se_key[i].key, what)) return g_se_key[i].n;
    return 0;
}

/* --- filters --- */
#define SE_FILTERS_MAX 8
typedef struct { se_filter_fn fn; void* user; } se_fslot;
static se_fslot g_se_f[SE_FILTER_COUNT][SE_FILTERS_MAX];
static int g_se_fn[SE_FILTER_COUNT];
static int se_filtered(int what) { return what >= 0 && what < SE_FILTER_COUNT && g_se_fn[what] > 0; }
static double se_filter(int what, uint32_t a, int32_t b, double v) {
    se_fslot copy[SE_FILTERS_MAX];
    int i, n;
    if (!se_filtered(what)) return v;
    for (n = g_se_fn[what], i = 0; i < n; i++) copy[i] = g_se_f[what][i];
    for (i = 0; i < n; i++) {
        double r = copy[i].fn(copy[i].user, what, a, b, v);
        if (r == r && r < 1e30 && r > -1e30) v = r; /* a NaN or an infinity is left out */
    }
    return v;
}
static int32_t se_i32(double v) {
    if (!(v == v)) return 0;
    return v >= 2147483647.0 ? 2147483647 : v <= -2147483647.0 ? -2147483647 : (int32_t)v;
}
static int se_add_filter(int what, se_filter_fn fn, void* user) {
    if (what < 0 || what >= SE_FILTER_COUNT || !fn) return SE_ERR_ARG;
    if (g_se_fn[what] >= SE_FILTERS_MAX) return SE_ERR_FULL;
    g_se_f[what][g_se_fn[what]].fn = fn, g_se_f[what][g_se_fn[what]].user = user, g_se_fn[what]++;
    return SE_OK;
}
static int se_remove_filter(int what, se_filter_fn fn, void* user) {
    int i;
    if (what < 0 || what >= SE_FILTER_COUNT || !fn) return SE_ERR_ARG;
    for (i = 0; i < g_se_fn[what]; i++)
        if (g_se_f[what][i].fn == fn && g_se_f[what][i].user == user) {
            for (g_se_fn[what]--; i < g_se_fn[what]; i++) g_se_f[what][i] = g_se_f[what][i + 1];
            return SE_OK;
        }
    return SE_ERR_ARG;
}

/* --- events --- */
#define SE_LISTENERS_MAX 16
typedef struct { se_event_fn fn; void* user; } se_lslot;
static se_lslot g_se_l[SE_LISTENERS_MAX];
static int g_se_ln;
static void se_event(int what, int32_t a, int32_t b) {
    se_lslot copy[SE_LISTENERS_MAX];
    int i, n = g_se_ln;
    for (i = 0; i < n; i++) copy[i] = g_se_l[i];
    for (i = 0; i < n; i++) copy[i].fn(copy[i].user, what, a, b);
}
static int se_listen(se_event_fn fn, void* user) {
    if (!fn) return SE_ERR_ARG;
    if (g_se_ln >= SE_LISTENERS_MAX) return SE_ERR_FULL;
    g_se_l[g_se_ln].fn = fn, g_se_l[g_se_ln].user = user, g_se_ln++;
    return SE_OK;
}
static int se_unlisten(se_event_fn fn, void* user) {
    int i;
    for (i = 0; i < g_se_ln; i++)
        if (g_se_l[i].fn == fn && g_se_l[i].user == user) {
            for (g_se_ln--; i < g_se_ln; i++) g_se_l[i] = g_se_l[i + 1];
            return SE_OK;
        }
    return SE_ERR_ARG;
}

/* --- the save, the run, weapons and Ratchet --- */
static int se_playing(void) { return D && g_level >= 0 && in_ram(hero_moby()); }
static int se_q_mode(void) { return g_mode <= 2 ? g_mode : 0; }
static int se_q_deathless(void) { return g_mode == 2 ? g_deathless : 0; }
static int se_q_run(void) { return D ? cycle() : 0; }
static float se_q_figure(int which) {
    static const int SED_OF[3] = {SED_ENEMY_HEALTH, SED_ENEMY_DAMAGE, SED_BOSS_HEALTH};
    if (which < 0 || which > 2) return 0.0f;
    return D && SE_UP(SED_OF[which]) ? figure(which) : 1.0f;
}
static int se_set_mode(int mode) {
    if (mode != 1 && mode != 2) return SE_ERR_ARG;
    if (!se_playing() || (g_mode == 2 && mode == 1) || (g_prompt_on && g_prompt_kind == 0)) return SE_ERR_REFUSED;
    if (g_mode == mode && g_asked_ver == se_ver()) return SE_OK;
    g_ask = 0;
    mode_set(mode);
    return SE_OK;
}
static int se_set_hold(int hold) {
    int n;
    if (!se_playing() || (n = cycle()) < 2) return SE_ERR_REFUSED;
    if (hold) g_dhold = (uint8_t)(n + 1);
    else if (g_dhold == (uint8_t)(n + 1)) g_dhold = 0;
    store_now();
    log_(g_dhold ? "another mod: difficulty held until the next run" : "another mod: difficulty not held", 0);
    se_event(SE_EVENT_HOLD, g_dhold == (uint8_t)(n + 1), 0);
    return SE_OK;
}
static int se_gold_item(int item) {
    int i;
    for (i = 0; i < 5; i++)
        if (GOLD_ITEMS[i] == item) return 1;
    return 0;
}
static int se_q_tier(int item) { return item > 0 && item < ITEM_COUNT && tiered(item) ? g_tier[item] : 0; }
static int se_q_platinum(int item) { return item > 0 && item < ITEM_COUNT && (g_effective & bit(item)) && !se_gold_item(item); }
static int se_q_gold(int item) { return item > 0 && item < ITEM_COUNT && (g_effective & bit(item)) && se_gold_item(item); }
static int se_q_gold_bolts(void) { return D ? gold_count() : 0; }
static int se_q_health_max(void) {
    int m;
    if (!D) return 0;
    m = (int32_t)rd32(oh_max_at());
    return m == 80 && SE_UP(SED_HEALTH_PAST_80) ? 80 + g_oh_max : m;
}
static int se_q_health_pool(void) { return D && (int32_t)rd32(oh_max_at()) == 80 && SE_UP(SED_HEALTH_PAST_80) ? g_oh_pool : 0; }

/* each tick of play: his most health rising within a level (a level up or a boost; not a load's fill) */
static void se_tick(void) {
    static int last = -1, level = -9;
    int now;
    if (!g_se_ln || !se_playing()) { last = -1; return; }
    now = se_q_health_max();
    if (level != g_level || last < 0) { level = g_level, last = now; return; }
    if (now > last && now - last <= 4) se_event(SE_EVENT_HEALTH_MAX, now, last);
    last = now;
}

static se_api g_se_api = {sizeof(se_api), 0, se_q_mode, se_q_deathless, se_q_run, se_vanilla_damage, se_q_figure, se_set_mode,
                          se_set_hold, se_q_tier, se_q_platinum, se_q_gold, se_q_gold_bolts, se_q_health_max,
                          se_q_health_pool, se_stand_down, se_is_down, se_add_filter, se_remove_filter, se_listen, se_unlisten};
