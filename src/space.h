/* Slim's Endgame: Mega space weapons and the Carbonox Starship Power Core (0.0.73, the user's spec, 19 Dec 2026).
 *
 * In Challenge Mode, once the Fusion Laser Cannons, Mega-Mine Launcher, Fast-lock Missile Launcher, Multi-Torpedo
 * Launcher or Nuclear Detonation Device is bought, Slim's Ship Shack sells its Mega version for its raritanium price
 * x 10,000 in bolts (Hardcore +25%). Mega deals 2x, Ultra 3x the weapon's own damage, then each tier 10% more,
 * compounding (Hyper ... Experimental). Kills of enemy ships with it level it: 80 a tier (200 for the Nuclear
 * Detonation Device), up to the run's most (Challenge Mode 1 Ultra, 2 Seraph, 3 on Experimental). A level-up the run
 * holds back is stored and given on reaching Wupash Nebula in a later playthrough; kills short of a level are kept
 * with the save (and carried into Challenge Mode). With every one at Experimental the Carbonox vendor on Yeedil sells
 * the Carbonox Starship Power Core (10,000,000 bolts, Hardcore +2,500,000): from then on space combat is the base
 * game's, no hit divided by the run's difficulty and no Mega multiplier.
 *
 * The Ship Shack (rac2-decomp): the vendor's mode 2 lists 0x1C-byte entries at its state +0x140 (count +0x740, cursor
 * +0x80, busy +0x84): icon, price, mask, value, catalogue row, name (an address), description (a text id)
 * (shop_build_vendor_list_by_flags, func_002F7738). Its confirm (UpdatePurchaseConfirmationDialog, L00_00374348)
 * takes the price from the save block +4 (raritanium) when it is enough, writes the equipment word (save block +0xF8,
 * g_equipment_bits) as the preview made it, (word & ~mask) | value, and marks the catalogue row bought. A Mega entry
 * has its weapon's own mask and value (owned: the word stays as it is) and sits where the game lists that weapon;
 * MSF's Browse Customs list is left alone (0.0.81). While a Mega entry is
 * under the cursor the raritanium word holds the bolts (put back each tick before anything else), so the game's own
 * price, "can't afford it", sound and payment are in bolts; the price label reads "Cost (Bolts):".
 *
 * The ship's weapons (L05 shared code): lasers class 4090 (UpdateFeltzinProjectile; pvars +4 the ship 4031, damage 3
 * with Fusion), missiles 0x1161 Fast-lock (homing record, flags 0x810000), mines 0x12D8 Mega (their tendrils' hits),
 * torpedoes 0x1182, the Nuclear Detonation Device 0x1191 (moby_explode_damage_nearby: a hit of 100 on every drawn
 * target). Each hit names its shot (+0x20 of the hit read), so its weapon is known where Slim's Endgame divides the
 * hit (hit_divide). A space ship's health is its motion record's (pvars +0x14): alive +0x110, health +0x148. */

enum { SW_LASER, SW_MINE, SW_MISSILE, SW_TORPEDO, SW_NUKE };
static const struct {
    const char* name;
    uint32_t mask, value; /* the base weapon owned: (equipment & mask) == value */
    int16_t cls;          /* its shots */
    uint8_t row, icon;    /* its catalogue row and Ship Shack icon (the game's entry's) */
    int32_t rar;          /* its raritanium price */
    uint8_t goal;         /* kills a tier */
} SW[SW_N] = {
    {"Fusion Laser Cannons", 0x40u, 0x40u, 4090, 8, 4, 30, 80},
    {"Mega-Mine Launcher", 0x180u, 0x100u, 0x12D8, 11, 6, 20, 80},
    {"Fast-lock Missile Launcher", 0x200u, 0x200u, 0x1161, 9, 8, 20, 80},
    {"Multi-Torpedo Launcher", 0xC00u, 0x800u, 0x1182, 10, 14, 20, 80},
    {"Nuclear Detonation Device", 0x1000u, 0x1000u, 0x1191, 4, 9, 60, 200},
};
static const char* const SW_WORD[6] = {"Mega", "Ultra", "Hyper", "Seraph", "Quantum", "Experimental"};
static const float SW_MULT[6] = {2.0f, 3.0f, 3.3f, 3.63f, 3.993f, 4.3923f};
#define SW_TEXT 0x7D50 /* the Mega entries' descriptions, SW_TEXT + w (no text of the game's) */
#define SW_SHIP 4031

static uint32_t equipment_at(void) { return R(D->progress) + 0xF8u; }
static int32_t sw_price(int w) { int32_t p = SW[w].rar * 10000; return g_mode == 2 ? p / 4 * 5 : p; }
static int sw_cap(void) { int c = cycle(); return c <= 0 ? 0 : c == 1 ? 2 : c == 2 ? 4 : 6; }
static int sw_for_sale(int w) {
    return cycle() >= 1 && !g_sw_tier[w] && (rd32(equipment_at()) & SW[w].mask) == SW[w].value;
}
static void sw_name(int w, char* b, int max) {
    int n = sappend(b, 0, max, SW_WORD[(g_sw_tier[w] ? g_sw_tier[w] : 1) - 1]);
    n = sappend(b, n, max, " ");
    b[sappend(b, n, max, SW[w].name)] = 0;
}

/* --- the level-up line ------------------------------------------------------------------------ */
static char g_sw_line[96];
static int g_sw_line_until;
static void sw_announce(int w, const char* what) {
    char b[96];
    int n;
    sw_name(w, b, sizeof b);
    n = sappend(g_sw_line, 0, sizeof g_sw_line, b);
    g_sw_line[n] = 0;
    g_sw_line_until = g_now + 4 * SECOND;
    log_(what, b);
}
static void sw_notice(void) { /* the game's notice box (TryClaimNotice) a tick at a time, as the relic line */
    typedef int (*notice_fn)(int, int, int);
    notice_fn notice;
    if (g_now >= g_sw_line_until || g_gold_prompt || (int32_t)rd32(R(D->game_mode)) != 0) return;
    notice = g_level >= 0 && g_level <= 30 && LV_NOTICE[D - DISCS][g_level] ? (notice_fn)g_api->function_at(LV_NOTICE[D - DISCS][g_level]) : 0;
    if (!notice) return;
    g_gold_prompt = g_sw_line;
    notice(1, D->prompt_text, 1);
}

/* --- kills ---------------------------------------------------------------------------------------- */
static int sw_enemy(int cls) { /* the space levels' enemy ships (NG++ space_missions.cpp; Wupash's fighters) */
    switch (g_level) {
    case 5: return cls == 3955 || cls == 3958 || cls == 4341;
    case 10: return cls == 3973 || cls == 3982 || cls == 3987;
    case 15: return cls == 3987 || cls == 4625 || cls == 4630;
    case 25: return cls == 2391;
    }
    return 0;
}
static int sw_up(int w) { /* the next tier by kills, if the run allows it */
    if (g_sw_tier[w] >= 6 || g_sw_tier[w] >= sw_cap()) return 0;
    g_sw_tier[w]++, g_sw_kills[w] = 0;
    sw_announce(w, "space weapon levelled up: ");
    return 1;
}
static void sw_kill(int w) {
    if (w < 0 || w >= SW_N || !g_sw_tier[w] || g_sw_tier[w] >= 6 || g_power_core) return;
    if (g_sw_store[w]) return; /* a stored level-up waits for Wupash: the count held */
    if (g_sw_kills[w] < SW[w].goal) g_sw_kills[w]++;
    if (g_sw_kills[w] < SW[w].goal || sw_up(w)) return;
    g_sw_store[w] = (uint8_t)(cycle() + 1); /* held back by this run: given at Wupash in a later one */
    {
        char b[96];
        sw_name(w, b, sizeof b);
        log_("space weapon level-up stored for Wupash Nebula next playthrough: ", b);
    }
}
#define SW_MARKS 64
static struct { uint32_t m; int16_t cls; int8_t w; int at; } g_sw_mark[SW_MARKS];
static int g_sw_mark_next;
static uint32_t sw_motion(uint32_t m) {
    uint32_t pv = rd32(m + 0x68u), mo;
    if (!(rd16(m + 0x34u) & 0x20u) || !in_ram(pv) || !in_ram(mo = rd32(pv + 0x14u))) return 0;
    return mo;
}
static void sw_mark(uint32_t victim, int w) {
    int k, cls = (int16_t)rd16(victim + 0xAA);
    if (!sw_enemy(cls)) return;
    for (k = 0; k < SW_MARKS && g_sw_mark[k].m != victim; k++) {}
    if (k == SW_MARKS) k = g_sw_mark_next++ % SW_MARKS;
    g_sw_mark[k].m = victim, g_sw_mark[k].cls = (int16_t)cls, g_sw_mark[k].w = (int8_t)w, g_sw_mark[k].at = g_now;
}
static void sw_marks_tick(void) {
    int k;
    for (k = 0; k < SW_MARKS; k++) {
        uint32_t m = g_sw_mark[k].m, mo;
        int dead;
        if (!m) continue;
        if (!space_level() || g_now - g_sw_mark[k].at > 3 * SECOND || g_now < g_sw_mark[k].at) { g_sw_mark[k].m = 0; continue; }
        if (!in_ram(m) || (int16_t)rd16(m + 0xAA) != g_sw_mark[k].cls || rd8(m + 0x20) >= 0x80) dead = 1;
        else dead = (mo = sw_motion(m)) != 0 && ((int32_t)rd32(mo + 0x148u) <= 0 || !rd32(mo + 0x110u));
        if (!dead) continue;
        g_sw_mark[k].m = 0;
        sw_kill(g_sw_mark[k].w);
    }
}

/* --- the hit: which Mega weapon, its multiplier (from hit_divide) --------------------------------- */
static int sw_of_hit(uint32_t hit) {
    uint32_t src = rd32(hit + 0x20), pv, owner;
    int cls, w;
    if (!in_ram(src)) return -1;
    cls = (int16_t)rd16(src + 0xAA);
    for (w = 0; w < SW_N && SW[w].cls != cls; w++) {}
    if (w == SW_N) return -1;
    if (w == SW_LASER) { /* his ship's laser shot (enemies' shots name their own ship) */
        if (!in_ram(pv = rd32(src + 0x68u)) || !in_ram(owner = rd32(pv + 4u)) || (int16_t)rd16(owner + 0xAA) != SW_SHIP) return -1;
        if (!(rd32(equipment_at()) & 0x40u)) return -1; /* the standard cannons */
    }
    return w;
}
static float space_scale(uint32_t victim, uint32_t hit) {
    int w;
    if (!D || !space_level() || g_power_core || player_side(victim) || (w = sw_of_hit(hit)) < 0 || !g_sw_tier[w]) return 1.0f;
    sw_mark(victim, w);
    return SW_MULT[g_sw_tier[w] - 1];
}

/* --- Wupash: a stored level-up given in a later playthrough ---------------------------------------- */
static int g_sw_wupash = -2;
static void sw_wupash(void) {
    int w;
    if (g_level != 25 || g_sw_wupash == g_level || (int32_t)rd32(R(D->game_mode)) != 0) {
        if (g_level != 25) g_sw_wupash = -2;
        return;
    }
    g_sw_wupash = g_level;
    for (w = 0; w < SW_N; w++) {
        if (!g_sw_store[w] || cycle() + 1 <= g_sw_store[w] || g_sw_tier[w] >= sw_cap()) continue;
        g_sw_store[w] = 0;
        sw_up(w);
    }
}

/* --- Slim's Ship Shack ------------------------------------------------------------------------------ */
static int g_sw_swapped, g_sw_w = -1;
static int32_t g_sw_rar, g_sw_bolts; /* the raritanium and bolts as they were, while the word holds the bolts */
static void shack_bought(int w) {
    char b[96];
    int n = 0;
    g_sw_tier[w] = 1, g_sw_kills[w] = 0, g_sw_store[w] = 0;
    sw_name(w, b, sizeof b);
    while (b[n]) n++;
    n = sappend(b, n, sizeof b, " bought for "), put_int(b, &n, sw_price(w)), b[sappend(b, n, sizeof b, " bolts")] = 0;
    log_("Ship Shack: ", b);
}
/* 0.0.81: a Mega bought is its price gone from the bolts the game was shown while it was under the cursor (the
 * user, 21 Dec: the equipment word is never touched; 0.0.73-0.0.80 used its bits 26-30, which hold MSF's paint
 * number) */
static void shack_unswap(void) {
    uint32_t p;
    int32_t word;
    if (!g_sw_swapped || !D) return;
    p = R(D->progress), word = (int32_t)rd32(p + 4u);
    if (word >= 0 && word < g_sw_bolts) {
        wr32(p, (uint32_t)word);
        if (g_sw_w >= 0 && !g_sw_tier[g_sw_w] && g_sw_bolts - word == sw_price(g_sw_w)) shack_bought(g_sw_w);
    }
    wr32(p + 4u, (uint32_t)g_sw_rar);
    g_sw_swapped = 0, g_sw_w = -1;
}
static int shack_entry_w(uint32_t e) { /* the Mega weapon an entry sells (its description id), -1 none */
    int32_t id = (int32_t)rd32(e + 0x18u);
    return id >= SW_TEXT && id < SW_TEXT + SW_N ? id - SW_TEXT : -1;
}
static void shack_tick(void) {
    uint32_t v, p = R(D->progress), e;
    int open, count, cursor, state, w, k, j;
    shack_unswap();
    v = R(D->vendor);
    open = (int32_t)rd32(R(D->game_mode)) == 5 && (int32_t)rd32(v + 0x50) == 2;
    if (!open || !g_guest_text) return;
    count = (int32_t)rd32(v + 0x740), cursor = (int32_t)rd32(v + 0x80), state = (int32_t)rd32(v + 0x84);
    if (count < 0 || count > 54) return;
    for (k = 0; k < count; k++) { /* MSF's Browse Customs (its ids 0x7E00-0x7EFF): left alone */
        int32_t id = (int32_t)rd32(v + 0x140u + 0x1Cu * (uint32_t)k + 0x18u);
        if (id >= 0x7E00 && id <= 0x7EFF) return;
    }
    if (state == 0) /* the list: each Mega for sale where the game lists its weapon (by catalogue row, before the paints) */
        for (w = 0; w < SW_N && count < 54; w++) {
            char b[96];
            if (!sw_for_sale(w)) continue;
            for (k = 0; k < count && shack_entry_w(v + 0x140u + 0x1Cu * (uint32_t)k) != w; k++) {}
            if (k < count) continue;
            for (k = 0; k < count; k++) {
                e = v + 0x140u + 0x1Cu * (uint32_t)k;
                if (rd32(e + 8u) == 0x1F0000u || (shack_entry_w(e) < 0 && (int32_t)rd32(e + 0x10u) > SW[w].row) ||
                    (shack_entry_w(e) >= 0 && SW[shack_entry_w(e)].row > SW[w].row))
                    break;
            }
            for (j = count; j > k; j--) { /* the rest moved on one */
                int q;
                for (q = 0; q < 0x1C; q += 4)
                    wr32(v + 0x140u + 0x1Cu * (uint32_t)j + (uint32_t)q, rd32(v + 0x140u + 0x1Cu * (uint32_t)(j - 1) + (uint32_t)q));
            }
            e = v + 0x140u + 0x1Cu * (uint32_t)k;
            b[sappend(b, sappend(b, 0, sizeof b, "Mega "), sizeof b, SW[w].name)] = 0;
            wr32(e + 0x00, SW[w].icon), wr32(e + 0x04, (uint32_t)sw_price(w));
            wr32(e + 0x08, SW[w].mask), wr32(e + 0x0C, SW[w].value); /* the weapon's own: buying it changes nothing */
            wr32(e + 0x10, SW[w].row); /* its own row: bought already, the game's mark changes nothing */
            wr32(e + 0x14, g_guest_text(g_mod, b)), wr32(e + 0x18, (uint32_t)(SW_TEXT + w));
            wr32(v + 0x740, (uint32_t)++count);
        }
    if (cursor < 0 || cursor >= count || (w = shack_entry_w(v + 0x140u + 0x1Cu * (uint32_t)cursor)) < 0) return;
    g_sw_rar = (int32_t)rd32(p + 4u), g_sw_bolts = (int32_t)rd32(p); /* a Mega under the cursor: the game prices, checks and pays in bolts */
    wr32(p + 4u, (uint32_t)g_sw_bolts);
    g_sw_swapped = 1, g_sw_w = w;
}

/* The Mega entries' descriptions, and "Cost (Raritanium):" over a Mega entry (by its words: its id differs by disc) */
static openrac_gaddr space_text(int32_t id, uint32_t original) {
    static const char COST[] = "Cost (\x0cRaritanium\x08):";
    char b[400];
    int w, k, n;
    if (!g_guest_text) return 0;
    if (id >= SW_TEXT && id < SW_TEXT + SW_N) {
        w = id - SW_TEXT;
        n = sappend(b, 0, sizeof b, "Twice the damage of the ");
        n = sappend(b, n, sizeof b, SW[w].name);
        n = sappend(b, n, sizeof b, ". Each ");
        put_int(b, &n, SW[w].goal);
        n = sappend(b, n, sizeof b, " kills of enemy ships take it a tier higher: Ultra (three times), then Hyper, Seraph, Quantum and Experimental. Paid in bolts.");
        b[n] = 0;
        return g_guest_text(g_mod, b);
    }
    if (!g_sw_swapped || original < 0x100000u) return 0;
    for (k = 0; COST[k] && rd8(original + (uint32_t)k) == (uint8_t)COST[k]; k++) {}
    if (COST[k] || rd8(original + (uint32_t)k)) return 0;
    return g_guest_text(g_mod, "Cost (\x0c" "Bolts\x08):");
}

static void space_tick(void) {
    shack_tick();
    sw_marks_tick();
    sw_wupash();
    sw_notice();
}
