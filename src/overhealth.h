/* --- Health past 80 (0.0.79, the user, 21 Dec) -------------------------------------------------- *
 * Ratchet's health XP keeps buying health past 80, each level costing more at the rate the game's own
 * last levels do, up to 400. The game's max stays 80 (its meter has no layout past 80: item_grid_layout
 * gives no columns, a division by 0), and the mod keeps what is past 80 as its own pool:
 * - Levels: the game's 66 nanotech levels (math_sum_table_entries_under_limit, the (cost, health) pairs
 *   D_L00_00262260, LEVEL0's copy in the install's iso_data) cost 80555 of g_experience_points / 32
 *   (g_player_stats +0xC, R(D->progress) + 0x14) in all, the last 3000; the mod's levels go on past the table
 *   (OH_COST). 0.0.103: the max is 4 + the table's levels + the mod's + the 10 boosts picked up, so XP alone
 *   reaches 80 and a boost picked up later still counts (oh_steps).
 * - A hit (Hero_TakeDamage, after the mod's own changes to it) takes from the pool first: what the game
 *   took from Ratchet's health (hero +0x24CC) is given back out of the pool.
 * - Nanotech: while the pool has room the orb is shown that much less health for its update (the game
 *   only sends pieces while health + pieces in flight is under the max), and what lands past 80 goes to
 *   the pool (nano_update).
 * - Full again as the game fills its own: each level's start (hero set-up: health = max) and back from
 *   a death; a new level's pip comes filled.
 * Shown over the game's 80 pips (0.0.79, the user: "draw it the same way and fake it"): k pips in
 * the top layer's colour, the bottom row's first then the top row's (0.0.80, the user: a hit takes the top
 * row first), each row left to right; the rest in the one under it (81-160 the V2 weapons' orange, 161-240 the Mega
 * yellow, 241-320 the Ultra blue, 321-400 the strong nanotech's magenta; g_item_level_colors, the
 * nanotech orb's colour b), each the game's own pip: shape 27 filled, shape 24's outline over it
 * (0x55F0C070), from the resident menu file (identical on the three discs), at the game's places
 * (menu_grid_compute_tile_placement at 41-80 pips: 10 rings a row 16 apart from (179, 21), the second
 * row 16 lower and 2 right; four pips a ring, mirrored; a shape's points x its scale word / 16, y up),
 * pulsing as the game's do (its colour word 0x80F0C070 <-> 0x80F0F0F0), each to a lighter shade of its own colour. The overlay's top
 * layer, playing only, while the meter shows. Not drawn when another mod has hidden the game's pips
 * (shape 27's scale 0: HD HUD). */
#define OH_MARK 0x7F7FFFFFu /* the pips' tile place's 4th word between ticks (FLT_MAX; the game sets 0) */
#define OH_MAX 320
#define OH_BASE 80555
#define OH_LAST 3000
/* 0.0.101 (the user, 23 Dec): pips 81-120 cost the game's last 40 levels' cost plus the same steps the game takes over
 * them, in order (its table: LEVEL0's D_L00_00262260, 66 levels, read off the install's disc data: the decomp builds it
 * from the disc), so pip 81 is 3000 + 20 and pip 120 is 3000 + 2400; 121-400 each cost what 120 did. Hardcore: every
 * pip past 80 costs the game's last level, 3000. (0.0.79-0.0.100: +90 each, to 3000 + 28800.) */
static const uint16_t OH_COST[40] = {3020, 3040, 3060, 3080, 3100, 3120, 3140, 3160, 3180, 3200, 3240, 3210, 3345, 3480,
                                     3615, 3750, 3885, 4020, 4155, 4290, 4425, 4560, 4650, 4740, 4740, 4740, 4740, 4740,
                                     4740, 4740, 4740, 4740, 4785, 4875, 4920, 5010, 5100, 5190, 5280, 5400};
static int64_t oh_xp(void) { return (int64_t)((int32_t)rd32(R(D->progress) + 0x14u) >> 5); }
/* 0.0.103 (the user, 23 Dec: "achieve those normally non-xp-achievable 10 pips with xp, grab the boost later, after 80,
 * and it still count"): the max is 4 + the game's table levels + the mod's levels past the table + the boosts picked up
 * (g_collection_progress_flags, 10 bytes at g_player_stats +0x28) + the debug's, up to 400. The game's own count
 * (hero_update_collection_progress: 4 + Hero_NanotechSteps + boosts) is given the mod's levels in Hero_NanotechSteps up
 * to 80, so the game raises its own max to 80 with its own level-up (message, effect, sound, the new pip's flash, the
 * XP bar); past 80 is the pool. The mod's levels cost OH_COST by their number (Hardcore 3000 each), from the table's end. */
#define OH_EXT_MAX 396
static int oh_ext(int64_t rem, int64_t* spent, int64_t* next) { /* the levels rem (XP >> 5 past the table) buys */
    int64_t sum = 0, cost = 0;
    int k = 0;
    for (; k < OH_EXT_MAX; k++) {
        cost = g_mode == 2 ? OH_LAST : OH_COST[k < 40 ? k : 39];
        if (rem < sum + cost) break;
        sum += cost;
    }
    *spent = sum, *next = cost;
    return k;
}
static int oh_boosts(void) {
    int j, n = 0;
    for (j = 0; j < 10; j++) n += rd8(R(D->progress) + 0x30u + (uint32_t)j) != 0;
    return n;
}
static int g_oh_total = -1; /* the max as the mod counts it (-1 not counted yet: no Hero_NanotechSteps) */
static openrac_rac2_Hero_NanotechSteps g_steps_original;
/* Hero_NanotechSteps(&start, &end, &count) (math_sum_table_entries_under_limit): the table's levels the XP buys added
 * to count, start and end the XP of the level bought last and the next (the HUD's XP bar). With the whole table
 * bought (start == end, its total), the mod's levels go on from there: the bar's start and end are theirs, and count
 * gets them up to 80 with the boosts the recount adds after. */
static int32_t oh_steps(uint32_t a0, uint32_t a1, uint32_t count) {
    int32_t before = (int32_t)rd32(count), r = g_steps_original(a0, a1, count);
    int lv = (int32_t)rd32(count) - before, ext = 0, boosts = oh_boosts(), extra, total;
    if (lv > 0 && rd32(a0) == rd32(a1)) {
        int64_t base = (int32_t)rd32(a0), spent, next;
        ext = oh_ext(oh_xp() - base, &spent, &next);
        wr32(a0, (uint32_t)(base + spent)), wr32(a1, (uint32_t)(base + spent + next));
    }
    total = 4 + lv + ext + boosts;
    extra = ext > 76 - lv - boosts ? 76 - lv - boosts : ext;
    if (extra > 0) wr32(count, (uint32_t)((int32_t)rd32(count) + extra));
    g_oh_total = total > 400 ? 400 : total;
    return r;
}
static int g_oh_pool, g_oh_max, g_oh_hp_was = -1, g_oh_dead;
static uint32_t oh_max_at(void) { return R(D->progress) + 8u; } /* g_player_stats +0 */
static int oh_hp(void) { return (int32_t)rd32(D->hero + 0x24CCu); }
static int space_level(void);
static int giant_clank(void);
/* 0.0.86 (the user, 23 Dec: pips drawn in ship combat): never in space combat or the Giant Clank sections */
static int oh_on(void) { return g_level >= 0 && !space_level() && !giant_clank() && rd8(D->hero + 0x22B4u) == 0 && (int32_t)rd32(oh_max_at()) == 80; }
/* without Hero_NanotechSteps (an OpenRAC before it): the levels past 80 from the table's total, as 0.0.79-0.0.102 */
static int oh_levels(void) {
    int64_t spent, next;
    int k = oh_xp() >= OH_BASE ? oh_ext(oh_xp() - OH_BASE, &spent, &next) : 0;
    return k > OH_MAX ? OH_MAX : k;
}
static void rs_absorbed(int n);
/* Ratchet himself: oh_on's tests without its max (0.0.104: the debug Max Health (L3) is gone, the user: none in the
 * shipped version) */
static int oh_ratchet(void) { return g_level >= 0 && !space_level() && !giant_clank() && rd8(D->hero + 0x22B4u) == 0; }
/* 0.0.103 (the user: no sound, effect or flash at a level past 80): the game's own level-up, from its recount
 * (hero_update_collection_progress): with its max found under its count (and its timer ref_L00_002D5EB8_00 at 11 or
 * more) it queues text 0x9A9, spawns its effect, shows the meter (0x168), sets entry 0x1235 and plays global sound 6,
 * then sets health and the max to the count. For a level past 80 the max is put at 79 for that recount (the count is
 * 80), so all of it is the game's, its refill to 80 too; 0.0.104 (the user: every level up refills all his health up
 * to the max) the health past 80 is filled with it. The new pip's flash is the overlay's (the game's own flash
 * colour). A recount that ran early out (1 tick in 16) leaves 79: put back, tried next tick. */
static int g_oh_lvlup;
static openrac_rac2_Hero_UpdateCollectionProgress g_recount_original;
static void oh_recount(void) {
    int lift = g_oh_lvlup && oh_ratchet() && (int32_t)rd32(oh_max_at()) == 80;
    if (lift) wr32(oh_max_at(), 79u);
    g_recount_original();
    if (!lift) return;
    if ((int32_t)rd32(oh_max_at()) == 79) { wr32(oh_max_at(), 80u); return; }
    g_oh_lvlup = 0, g_oh_pool = g_oh_max;
}
static int g_oh_settled; /* 0.0.103: a rise past it is a level up (not a load's fill) */
static void oh_reset(void) { g_oh_max = 0, g_oh_hp_was = -1, g_oh_dead = 0, g_oh_settled = 0; } /* a new level, and (0.0.99) every load, a death's resume too: filled as the game fills its own */
static void pool_damage(int32_t amount) {
    int was = oh_hp(), lost, give;
    take_damage(amount);
    if (g_mk_nohit && was - oh_hp() > 0) g_mk_was_hit = 1; /* 1.0.7: a hit in a no-hit Maktar challenge, Overhealth's too (maktar.h) */
    if (g_oh_pool <= 0 || !oh_on() || (lost = was - oh_hp()) <= 0) return;
    give = lost < g_oh_pool ? lost : g_oh_pool;
    wr32(D->hero + 0x24CCu, (uint32_t)(oh_hp() + give)), g_oh_pool -= give;
    rs_absorbed(give); /* 0.0.84: still damage taken (runstats.h) */
}

/* the overlay's copy, taken each tick */
typedef struct {
    int ok, pool, health, bar, flash, flash_t, flash_from, flash_n;
    uint32_t pulse, fill0, fill1, back;
    float screen_h, fade, bx0, bx1, bxf, by0, by1;
} oh_snap;
static int g_oh_flash, g_oh_flash_from, g_oh_flash_n;
/* 0.0.103 (the user: the bar slightly off, and the game's is a slight gradient): the game's own bar, as
 * hud_meter_bar_update (decomp 0034AA30.c) places it below 80 and hud_draw_progress_bar (0032EB28-math-g8.c) draws it:
 * the bar is the meter's +0xF4 (limit +0x3C 146 wide, back colour +0x44 0x60442D00, size +4 its height [1], colours +0xC
 * 0x8049C1FF -> 0x80001EFF left to right over the filled part), at x = its x offset + the meter's x, y = (int)((its y
 * offset + the meter's y) x g_hud_scale + 0.5), 5 up in g_hud_mode 1. The four are read where the game's function loads
 * them (lui + lwc1 / lw, found in its code: v1.01 0x1AE798 31.0, 0x1B23A4, 0x1AE79C 39.0, 0x1B23A0). */
static const uint32_t OH_BAR_FN[3] = {0x34AA30u, 0x34B770u, 0x34CBF8u};
static uint32_t g_bar_ref[4];
static int g_bar_refs = -1, g_bar_logged;
static void oh_bar_refs(void) {
    uint32_t fn = OH_BAR_FN[D - DISCS], hi[32], f[3] = {0, 0, 0}, im = 0;
    int k, nf = 0;
    for (k = 0; k < 32; k++) hi[k] = 0;
    for (k = 0; k < 120 && in_ram(fn + 4u * (uint32_t)k); k++) {
        uint32_t w = rd32(fn + 4u * (uint32_t)k), op = w >> 26, rs = w >> 21 & 31, rt = w >> 16 & 31, imm = (uint32_t)(int32_t)(int16_t)(w & 0xFFFF);
        if (op == 0x0F) hi[rt] = (w & 0xFFFF) << 16;
        else if (op == 0x31) { if (hi[rs] && nf < 3) f[nf++] = hi[rs] + imm; }
        else if (op == 0x23) { if (hi[rs] && nf >= 1 && !im) im = hi[rs] + imm; hi[rt] = 0; }
    }
    g_bar_refs = nf == 3 && im && f[1] == im + 4u && f[2] == f[0] + 4u;
    if (g_bar_refs) g_bar_ref[0] = f[0], g_bar_ref[1] = f[1], g_bar_ref[2] = f[2], g_bar_ref[3] = im;
    log_(g_bar_refs ? "XP bar: the game's place found" : "XP bar: the game's place not found, its v1.01 numbers used", 0);
}
static float oh_ref(int i, float lo, float hi_, float dflt) {
    float v;
    if (g_bar_refs != 1) return dflt;
    v = rdf(R(g_bar_ref[i]));
    if (!(v > lo && v < hi_)) v = rdf(g_api->relocate_level_data(g_level, g_bar_ref[i]));
    return v > lo && v < hi_ ? v : dflt;
}
static void oh_bar(uint32_t m, float frac, oh_snap* s) {
    uint32_t bar = m + 0xF4u, pos = rd32(m + 8u), size = rd32(bar + 4u), fill = rd32(bar + 0xCu);
    float xoff, yoff, sc, x, y, h, lim, u;
    int mode, iy;
    if (!in_ram(pos)) return;
    if (g_bar_refs < 0) oh_bar_refs();
    xoff = oh_ref(0, 0.0f, 512.0f, 31.0f), sc = oh_ref(1, 0.3f, 3.0f, 448.0f / s->screen_h), yoff = oh_ref(2, 0.0f, 448.0f, 39.0f);
    mode = g_bar_refs == 1 ? (int32_t)rd32(R(g_bar_ref[3])) : 0;
    lim = (float)(int32_t)rd32(bar + 0x3Cu);
    if (!(lim > 50.0f && lim < 400.0f)) lim = 146.0f;
    h = in_ram(size) ? rdf(size + 4u) : 0.0f;
    if (!(h >= 1.0f && h < 16.0f)) h = (float)(int)(3.0f * sc + 0.5f);
    x = xoff + rdf(pos), y = (yoff + rdf(pos + 4u)) * sc + 0.5f;
    iy = mode == 1 ? (int)(y - 5.0f) : (int)y;
    u = 448.0f / (s->screen_h * sc); /* the game's picture (sh x g_hud_scale tall) to the overlay's 448 */
    s->bx0 = (float)(int)x, s->bx1 = (float)(int)(x + lim), s->bxf = (float)(int)(x + lim * frac);
    s->by0 = (float)iy * u, s->by1 = (float)(int)((float)iy + h) * u;
    s->fill0 = in_ram(fill) && rd32(fill) ? rd32(fill) : 0x8049C1FFu, s->fill1 = in_ram(fill) && rd32(fill + 4u) ? rd32(fill + 4u) : 0x80001EFFu;
    s->back = rd32(bar + 0x44u) ? rd32(bar + 0x44u) : 0x60442D00u;
    s->bar = 1;
    if (!g_bar_logged) { /* once a run: the numbers it was placed by */
        char b[160];
        int n = sappend(b, 0, sizeof b, "XP bar x100: meter ");
        g_bar_logged = 1;
        put_int(b, &n, (int)(rdf(pos) * 100.0f)), n = sappend(b, n, sizeof b, " "), put_int(b, &n, (int)(rdf(pos + 4u) * 100.0f));
        n = sappend(b, n, sizeof b, ", offsets "), put_int(b, &n, (int)(xoff * 100.0f)), n = sappend(b, n, sizeof b, " "), put_int(b, &n, (int)(yoff * 100.0f));
        n = sappend(b, n, sizeof b, ", hud scale "), put_int(b, &n, (int)(sc * 100.0f)), n = sappend(b, n, sizeof b, " mode "), put_int(b, &n, mode);
        n = sappend(b, n, sizeof b, ", screen height "), put_int(b, &n, (int)(s->screen_h * 100.0f));
        n = sappend(b, n, sizeof b, ", height "), put_int(b, &n, (int)(h * 100.0f)), n = sappend(b, n, sizeof b, ", y "), put_int(b, &n, (int)(s->by0 * 100.0f));
        b[n] = 0, log_(b, 0);
    }
}
static volatile oh_snap g_oh_s;
static const uint32_t OH_METER[3] = {0x7E8u, 0x808u, 0x808u};
static int oh_shape_hidden(uint32_t res, int id) { /* another mod has set the shape's scale to 0 */
    const uint32_t table = res + 0x8710u;
    int32_t i, n = (int32_t)rd32(table + 0x18u);
    for (i = 0; i < n && i < 1024; i++)
        if ((int32_t)rd32(table + 0x1Cu + 8u * (uint32_t)i) == id) {
            uint32_t s = rd32(table + 0x20u + 8u * (uint32_t)i);
            return in_ram(s) && rdf(s + 0xCu) == 0.0f;
        }
    return 0;
}
static int g_oh_calm, g_oh_phase = -1, g_oh_have;
static uint32_t g_oh_loads;
static float g_oh_at[3];
static void oh_calm_tick(void) { /* the Nanotech Bar's calm_tick */
    openrac_play_status ps;
    openrac_pose pose;
    int held = 0, k;
    for (k = 0; k < (int)sizeof ps; k++) ((uint8_t*)&ps)[k] = 0;
    for (k = 0; k < (int)sizeof pose; k++) ((uint8_t*)&pose)[k] = 0;
    ps.size = sizeof ps, pose.size = sizeof pose;
    if (!g_api->play_status || g_api->play_status(&ps) != OPENRAC_HOOK_OK) { g_oh_calm = 60; return; }
    if (ps.phase != OPENRAC_PLAY_PLAYING && ps.phase != OPENRAC_PLAY_MENU) held = 1;
    if (g_oh_phase == OPENRAC_PLAY_MENU && ps.phase == OPENRAC_PLAY_PLAYING) held = 1;
    if (ps.loads != g_oh_loads) held = 1, g_oh_have = 0;
    g_oh_phase = ps.phase, g_oh_loads = ps.loads;
    if (g_api->hero_pose && g_api->hero_pose(&pose) == OPENRAC_HOOK_OK) {
        float dx = pose.position[0] - g_oh_at[0], dy = pose.position[1] - g_oh_at[1], dz = pose.position[2] - g_oh_at[2];
        if (g_oh_have && dx * dx + dy * dy + dz * dz > 36.0f) held = 1;
        g_oh_at[0] = pose.position[0], g_oh_at[1] = pose.position[1], g_oh_at[2] = pose.position[2], g_oh_have = 1;
    } else held = 1, g_oh_have = 0;
    g_oh_calm = held ? 0 : g_oh_calm < 60 ? g_oh_calm + 1 : 60;
}
static void oh_refill(void) { if (g_oh_pool < g_oh_max) g_oh_pool = g_oh_max; } /* full again, as the game fills its own */
static void oh_tick(void) {
    uint32_t res, m, p;
    int k, hp, h = (int32_t)rd32(D->screen + 4u);
    oh_snap s;
    oh_calm_tick();
    s.ok = 0, s.pool = 0, s.health = 0, s.pulse = 0x80F0C070u, s.fade = 0.0f, s.bar = 0, s.screen_h = h >= 300 && h <= 600 ? (float)h : 416.0f;
    s.flash = g_oh_flash > 0 ? g_oh_flash-- : 0, s.flash_t = 180 - s.flash, s.flash_from = g_oh_flash_from, s.flash_n = g_oh_flash_n;
    if (g_level >= 0 && (int32_t)rd32(oh_max_at()) != 80) g_oh_pool = 0, g_oh_max = 0; /* not past 80: none */
    if (oh_hp() <= 0 && g_level >= 0) g_oh_dead = 1; /* 0.0.86: a death seen whatever the hero's mode then */
    if (oh_on()) {
        hp = oh_hp(), k = g_oh_total >= 0 ? g_oh_total - 80 : oh_levels();
        if (k < 0) k = 0;
        if (k > OH_MAX) k = OH_MAX;
        if (k > g_oh_max) { /* a new level's pip filled (and a load's: all) */
            if (g_oh_settled) /* 0.0.103: a level up: the game's own (oh_recount) and the new pips' flash */
                g_oh_lvlup = 1, g_oh_flash = 180, g_oh_flash_from = g_oh_pool, g_oh_flash_n = k - g_oh_max;
            g_oh_pool += k - g_oh_max;
        }
        g_oh_max = k, g_oh_settled = 1;
        if ((g_oh_dead || g_oh_hp_was == 0) && hp > 0) g_oh_pool = k, g_oh_dead = 0; /* back from a death: full (0.0.86: health can go below 0, and the hero's mode can change while he dies) */
        if (g_oh_pool > k) g_oh_pool = k;
        g_oh_hp_was = hp;
        res = rd32(R(RESIDENT[D - DISCS])), m = res + 0x36F28u + 0x7A0u + OH_METER[D - DISCS];
        /* 0.0.89 (the user, 23 Dec: drawn while dead, over black screens): the meter's own show and hide, as the
         * Nanotech Bar has them: its fade (the alpha of the colour its frame lines point at, +0xA8 +0xC, out of 0x55),
         * none while a level's own HUD (cb2) or the Mining HUD is up, none until play has run calmly for 60 ticks
         * (oh_calm: not held at loads, out of play, a far jump of Ratchet's), none at 0 health */
        static const uint32_t CB2[3] = {0x3F36Cu, 0x3F9F4u, 0x3FAA4u}, MINE[3] = {0x3F37Cu, 0x3FA04u, 0x3FAB4u};
        uint32_t c = in_ram(m + 0xB4u) ? rd32(m + 0xB4u) : 0, tp = in_ram(m + 0x24u) && !rd32(m + 0x24u) ? rd32(m + 0x10u) : 0;
        float fade = in_ram(c) ? (float)(rd32(c) >> 24) / 85.0f : 1.0f;
        /* 1.0.7 (the user: Overhealth left up for a moment as the game pauses or a scene starts): drawn only in a
         * tick the game drew its own pips in. meter_draw (UiMeter at m) runs only while the game draws its HUD
         * (level_run_callbacks_and_draw: not in a scene, a menu, or under a hook that holds it) and the meter is
         * shown (+0xC), and sets its tile sprite's place (+0x10, the widget's position, its own: +0x24 0) before
         * each pip, its 4th word to 0. The mod marks that word after each tick: still marked, nothing drawn. */
        int drawn = 1;
        if (in_ram(tp) && in_ram(tp + 12u)) drawn = rd32(tp + 12u) != OH_MARK, wr32(tp + 12u, OH_MARK);
        if (fade > 1.0f) fade = 1.0f;
        if (in_ram(res) && in_ram(m + 0x400u) && (int32_t)rd32(R(D->game_mode)) == 0 && rd32(m + 0xCu) &&
            (int32_t)rd32(m + 4u) == 80 && !oh_shape_hidden(res, 27) && hp > 0 && fade > 0.01f && g_oh_calm >= 60 && drawn &&
            !rd32(res + CB2[D - DISCS]) && !rd32(res + MINE[D - DISCS])) {
            s.fade = fade;
            /* 0.0.95 (the user: ours don't breathe): the pips' colour is **(meter + 0x1C8) (DrawSegmentedRingMeter), which
             * the meter's fade at +0x140 swings between 0x80F0C070 and 0x80F0F0F0, 0.005 a tick, back and forth
             * (decomp 00349D58.c). 0.0.79-0.0.94 read it a pointer too deep, so always had the first colour. */
            p = rd32(m + 0x1C8u);
            s.pulse = in_ram(p) ? rd32(p) : 0x80F0C070u;
            s.health = (int32_t)rd32(m), s.pool = g_oh_pool, s.ok = 1;
            /* the way to the next level: the bar's start and end in the hero (+0x2530, +0x252C), as Hero_NanotechSteps
             * set them; none at 400 (the game's own bar goes at its max) */
            if (g_oh_total >= 0 ? g_oh_total < 400 : k < OH_MAX) {
                int64_t a = (int32_t)rd32(D->hero + 0x2530u), b = (int32_t)rd32(D->hero + 0x252Cu), x = oh_xp(), spent, next;
                if (g_oh_total < 0 && x >= OH_BASE) oh_ext(x - OH_BASE, &spent, &next), a = OH_BASE + spent, b = a + next;
                if (b > a) oh_bar(m, x <= a ? 0.0f : x >= b ? 1.0f : (float)(x - a) / (float)(b - a), &s);
            }
        }
    }
    g_oh_s = s;
}

/* the game's pips (resident menu file, shapes 27 and 24): points, then quads (each cyclic; a triangle
 * repeats its last) */
static const int16_t OH_FILL[] = {-24572, 2, -12444, 3, -24572, 8610, 0, 11324, -9844, 21647, 0, 21644};
static const uint8_t OH_FILL_Q[] = {0, 1, 2, 2, 1, 3, 4, 2, 4, 3, 5, 5};
static const int16_t OH_LINE[] = {-24572, 9038, -24572, 2, -22412, 1926, -22412, 7882, -10276, 3, -12384, 1927,
                                  -10128, 21823, -8928, 19819, 84, 9824, -2252, 11295, 84, 21820, -2252, 19819};
static const uint8_t OH_LINE_Q[] = {0, 1, 2, 3, 1, 4, 5, 2, 6, 0, 3, 7, 4, 8, 9, 5, 8, 10, 11, 9, 10, 6, 7, 11};
/* 0.0.86 (the user's screenshot, 23 Dec: ours inside the game's): x 1.375, the game's pip measured over ours */
#define OH_FILL_S (0.0033861541f / 16.0f * 1.375f) /* their scale words 0x3B5DEA3D, 0x3B726311 */
#define OH_LINE_S (0.0036985318f / 16.0f * 1.375f)
static const uint8_t OH_RGB[5][3] = {{0, 0, 0}, {0xFF, 0xA1, 0x29}, {0xD7, 0xD7, 0x40}, {0x40, 0x80, 0xF0}, {0xFF, 0x80, 0xFF}};
static int g_oh_img = -1, g_bar_img = -1;
static uint32_t g_bar_c[2];
static void oh_shape(const openrac_overlay* o, const int16_t* v, const uint8_t* qd, int nq, float sc, float tx, float ty,
                     float sx, float sy, float kx, float ky, float sh, uint32_t rgba) {
    static const float uv[8] = {0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f};
    static const int ORDER[4] = {0, 1, 3, 2}; /* a cyclic quad as the strip image_quad draws */
    int i, j;
    for (i = 0; i < nq; i++) {
        float xy[8];
        for (j = 0; j < 4; j++) {
            int p = qd[4 * i + ORDER[j]];
            float x = tx + (float)v[2 * p] * sc * sx, down = -(float)v[2 * p + 1] * sc * sy;
            xy[2 * j] = 256.0f + (x - 256.0f) * kx;
            xy[2 * j + 1] = 224.0f + ((ty / sh + down / 416.0f) * 448.0f - 224.0f) * ky;
        }
        o->image_quad(o->context, g_oh_img, xy, uv, rgba);
    }
}
static void oh_overlay(const openrac_overlay* o) {
    oh_snap s = g_oh_s;
    int i, n, k;
    float aspect, kx, ky, t;
    uint32_t line;
    if (!s.ok || o->size < offsetof(openrac_overlay, aspect) + sizeof(float) || !o->image_quad) return;
    if (g_oh_img < 0) {
        static uint8_t white[16] = {255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255};
        openrac_overlay_image im;
        im.size = sizeof im, im.width = 2, im.height = 2, im.rgba = white, im.flags = 0;
        g_oh_img = g_api->overlay_image_create ? g_api->overlay_image_create(g_mod, &im) : 0;
    }
    if (g_oh_img <= 0) return;
    aspect = o->aspect > 0.1f ? o->aspect : 4.0f / 3.0f;
    kx = aspect > 4.0f / 3.0f ? (4.0f / 3.0f) / aspect : 1.0f, ky = aspect < 4.0f / 3.0f ? aspect / (4.0f / 3.0f) : 1.0f;
    t = ((float)(int)(s.pulse & 0xFFu) - 112.0f) / 128.0f, t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    n = (s.pool - 1) / 80 + 1, k = s.pool - 80 * (n - 1);
    line = 0x70C0F000u | (uint32_t)((float)(0x55 * 255 / 0x80) * s.fade);
    if (o->set_blend) o->set_blend(o->context, OPENRAC_OVERLAY_BLEND_ALPHA);
    /* 0.0.101 (the user: show the progress): at 80 the game hides its XP bar (hud_meter_bar_update draws it only below
     * 80); the mod draws it as the game does (0.0.103, oh_bar): the back over the whole width, then the filled part in a
     * gradient from the left colour to the right (the two colours of the GS quad's left and right edges: here a two-texel
     * picture, smooth, sampled from the first texel's middle to the second's). GS colours are 0xAABBGGRR, 0x80 opaque. */
    if (s.bar) {
        static const float uvw[8] = {0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, uvg[8] = {0.25f, 0.5f, 0.75f, 0.5f, 0.25f, 0.5f, 0.75f, 0.5f};
        float xy[8], y0 = 224.0f + (s.by0 - 224.0f) * ky, y1 = 224.0f + (s.by1 - 224.0f) * ky;
        uint32_t a = s.back >> 24, back = (s.back & 0xFFu) << 24 | (s.back >> 8 & 0xFFu) << 16 | (s.back >> 16 & 0xFFu) << 8;
        a = a >= 0x80u ? 255u : a * 255u / 0x80u;
        xy[1] = xy[3] = y0, xy[5] = xy[7] = y1;
        xy[0] = xy[4] = 256.0f + (s.bx0 - 256.0f) * kx, xy[2] = xy[6] = 256.0f + (s.bx1 - 256.0f) * kx;
        o->image_quad(o->context, g_oh_img, xy, uvw, back | (uint32_t)((float)a * s.fade));
        if (s.bxf > s.bx0) {
            if (g_bar_img < 0 || g_bar_c[0] != s.fill0 || g_bar_c[1] != s.fill1) {
                uint8_t px[8];
                openrac_overlay_image im;
                int j;
                for (j = 0; j < 2; j++) {
                    uint32_t c = j ? s.fill1 : s.fill0;
                    px[4 * j] = (uint8_t)c, px[4 * j + 1] = (uint8_t)(c >> 8), px[4 * j + 2] = (uint8_t)(c >> 16), px[4 * j + 3] = 255;
                }
                im.size = sizeof im, im.width = 2, im.height = 1, im.rgba = px, im.flags = OPENRAC_OVERLAY_IMAGE_SMOOTH;
                g_bar_img = g_api->overlay_image_create ? g_api->overlay_image_create(g_mod, &im) : 0;
                g_bar_c[0] = s.fill0, g_bar_c[1] = s.fill1;
            }
            a = s.fill0 >> 24, a = a >= 0x80u ? 255u : a * 255u / 0x80u;
            xy[2] = xy[6] = 256.0f + (s.bxf - 256.0f) * kx;
            if (g_bar_img > 0) o->image_quad(o->context, g_bar_img, xy, uvg, 0xFFFFFF00u | (uint32_t)((float)a * s.fade));
        }
    }
    if (s.pool <= 0) return;
    for (i = 0; i < 80 && i < s.health; i++) {
        int layer = i < k ? n : n - 1, ring = i >> 2, q = i & 3, row = ring >= 10, c; /* 0.0.86: back to 0.0.79's order (the user: the game drains the bottom row first) */
        float tx = 179.0f + 16.0f * (float)(ring % 10) + (q >= 2 ? 0.5f : 0.0f) + (row ? 2.0f : 0.0f);
        float ty = 21.0f + 16.0f * (float)row + ((q & 1) ? 0.5f : 0.0f), sx = q >= 2 ? -1.0f : 1.0f, sy = (q & 1) ? -1.0f : 1.0f;
        uint32_t rgba = (uint32_t)(255.0f * s.fade);
        int lv = (layer - 1) * 80 + i; /* the pool's level this pip shows */
        if (layer <= 0) continue;
        if (s.flash > 0 && lv >= s.flash_from && lv < s.flash_from + s.flash_n) {
            /* 0.0.103: a new level's pip flashes as the game's new pips do (DrawSegmentedRingMeter, 180 ticks:
             * math_ping_pong_blend_values(-1, 0x22222222, 10): from 0x22 to 0xFF and back each 20 ticks, alpha too) */
            int ph = s.flash_t % 20;
            float am = ph < 10 ? (float)ph / 10.0f : 1.0f - (float)(ph - 10) / 10.0f;
            uint32_t v = 0x22u + (uint32_t)((float)(0xFF - 0x22) * am), al = v >= 0x80u ? 255u : v * 255u / 0x80u;
            rgba = v << 24 | v << 16 | v << 8 | (uint32_t)((float)al * s.fade);
            oh_shape(o, OH_FILL, OH_FILL_Q, 3, OH_FILL_S, tx, ty, sx, sy, kx, ky, s.screen_h, rgba);
            oh_shape(o, OH_LINE, OH_LINE_Q, 6, OH_LINE_S, tx, ty, sx, sy, kx, ky, s.screen_h, line);
            continue;
        }
        /* 0.0.100 (the user: the stages are hard to tell apart pulsing to white): to a lighter shade of its own colour,
         * halfway to white at the pulse's top */
        for (c = 0; c < 3; c++) rgba |= (uint32_t)(OH_RGB[layer][c] + (int)((float)(255 - OH_RGB[layer][c]) * 0.5f * t)) << (24 - 8 * c);
        oh_shape(o, OH_FILL, OH_FILL_Q, 3, OH_FILL_S, tx, ty, sx, sy, kx, ky, s.screen_h, rgba);
        oh_shape(o, OH_LINE, OH_LINE_Q, 6, OH_LINE_S, tx, ty, sx, sy, kx, ky, s.screen_h, line);
    }
}

/* Nanotech (0.0.78; 0.0.79 the pool): the orb's update (nanotech_ball_update, func_003136D0) adds to the
 * hero's health (hero +0x24CC) as each piece lands, 1 a piece (4 in challenge mode,
 * g_nanotech_amount_alt), x4 for the special orb (its pvars +0x57), at most g_player_stats +0 (4 in hero
 * mode 1, hero +0x22B4). In CM3 and on (the user, 21 Dec) a piece is 8, a special one's 24. The pieces
 * landed are the rise over the game's amount (rounded up); past the max they fill the pool. */
static void nano_update(uint32_t m) {
    uint32_t at = D->hero + 0x24CCu, pv = rd32(m + 0x68);
    int32_t was = (int32_t)rd32(at), tmp = was, now, top, base, want, t, room = 0;
    int special = in_ram(pv) && rd8(pv + 0x57), c = cycle();
    top = rd8(D->hero + 0x22B4u) == 1 ? 4 : (int32_t)rd32(oh_max_at());
    base = c >= 1 ? (special ? 16 : 4) : (special ? 4 : 1);
    want = c >= 3 ? (special ? 24 : 8) : base;
    if (was > 0 && oh_on() && g_oh_max > g_oh_pool) { /* room in the pool: the orb sees that much less health */
        room = g_oh_max - g_oh_pool, tmp = was - room;
        if (tmp < 1) tmp = 1;
        wr32(at, (uint32_t)tmp);
    }
    g_nano_original(m);
    now = (int32_t)rd32(at);
    if (tmp != was) wr32(at, (uint32_t)was);
    if (was <= 0 || now <= tmp || (tmp == was && want == base)) return;
    t = was + (now - tmp + base - 1) / base * want;
    if (t > top) {
        if (room) g_oh_pool += t - top;
        if (g_oh_pool > g_oh_max) g_oh_pool = g_oh_max;
        t = top;
    }
    wr32(at, (uint32_t)t);
}
