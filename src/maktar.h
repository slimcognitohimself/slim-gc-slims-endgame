/* --- Maktar's arena: the mod's challenges (0.0.55, the user, 15 Dec) ---------------------------- *
 * The challenge menu (arena_update_challenge_menu, controller moby class 2905 in state 7; its state
 * block at +0x68: +0x118 the challenge shown, +0x11A the cursor's repeat timer, +0x120 the challenge
 * run) steps through the 14 challenges with Right (0x2000) and Left (0x8000). Right on the last one
 * open (the game's cursor stays, its timer 0) turns to the mod's page: its challenges, Right and
 * Left between them (the game's own Right and Left are kept from it there), Left from the first back
 * to the game's last. A mod challenge is shown and run in slot MK_S (Ultimate Challenge, which has no
 * rule of its own): the slot's record (g_arena_challenge_table_2, 24 bytes {s16 waves, s16, rows,
 * s32 the challenge to beat first, s32 reward, s32, s32}) is pointed at the mod's (its rows, 20 bytes a
 * wave), the slot's wins byte in g_game_flag_table (its save index MK_SAVE) holds the mod's wins, and
 * its name (arena_get_challenge_name_text's jump table, read from the level's code) reads the mod's;
 * all put back when the page closes (a win counted first). The game's own Cross, Circle and Square,
 * reward, wins and decay run as for the slot. The wins are kept in the book of tiers (g_mk_wins). */
static const uint8_t MK_SAVE[14] = {0x31, 0x34, 0x32, 0x33, 0x35, 0x36, 0x37, 0x38, 0x91, 0x39, 0x3A, 0x3B, 0x92, 0x93};
static const uint8_t MK_WAVES[14] = {6, 5, 1, 2, 1, 4, 10, 15, 4, 1, 20, 16, 1, 9}; /* to know the table by */
static const uint32_t MK_NAME_FN[3] = {0x3FE1B0u, 0x3FF768u, 0x402940u}; /* arena_get_challenge_name_text */
#define MK_S 11
#define MK_CLASS 2905
static const uint8_t MK_TOURNAMENT[30][11] = { /* per wave: A, B, Flamethrower, BladeBall, hazards B, hazards A, attackers 1, attackers 2, Chainblade, B2 Brawler, spawn points */
    {16, 4, 4, 8, 12, 6, 0, 3, 0, 0, 6}, {0, 0, 8, 8, 12, 6, 0, 3, 0, 0, 6}, {0, 8, 4, 6, 12, 6, 0, 3, 0, 0, 6},
    {10, 6, 3, 8, 12, 6, 0, 3, 0, 0, 6}, {16, 8, 0, 0, 12, 6, 0, 3, 0, 0, 6}, {0, 0, 0, 4, 12, 0, 0, 6, 1, 0, 6},
    {16, 4, 4, 8, 12, 6, 0, 3, 0, 0, 6}, {0, 0, 8, 8, 12, 6, 0, 3, 0, 0, 6}, {0, 8, 4, 6, 12, 6, 0, 3, 0, 0, 6},
    {10, 6, 3, 8, 12, 6, 0, 3, 0, 0, 6}, {0, 0, 0, 0, 12, 0, 0, 6, 0, 1, 6}, {5, 4, 0, 0, 12, 6, 0, 3, 0, 0, 6},
    {6, 0, 4, 12, 12, 6, 0, 3, 0, 0, 6}, {7, 0, 0, 16, 12, 6, 0, 3, 0, 0, 6}, {8, 0, 0, 8, 12, 0, 0, 6, 1, 0, 6},
    {9, 0, 0, 8, 12, 0, 0, 6, 0, 0, 6}, {10, 2, 4, 0, 12, 6, 0, 3, 0, 0, 6}, {11, 6, 0, 8, 12, 6, 0, 3, 0, 1, 6},
    {12, 4, 0, 0, 12, 6, 0, 3, 0, 0, 6}, {13, 0, 0, 0, 12, 0, 0, 6, 1, 0, 6}, {14, 4, 0, 12, 12, 6, 0, 3, 0, 0, 6},
    {15, 0, 4, 12, 12, 6, 0, 3, 0, 0, 6}, {16, 0, 0, 0, 12, 6, 0, 3, 0, 0, 6}, {17, 8, 0, 0, 12, 6, 0, 3, 0, 0, 6},
    {18, 0, 0, 0, 12, 0, 0, 6, 0, 0, 6}, {19, 4, 0, 0, 12, 6, 0, 3, 0, 0, 6}, {20, 0, 0, 8, 12, 6, 0, 3, 0, 1, 6},
    {21, 0, 0, 8, 12, 6, 0, 3, 1, 0, 6}, {22, 0, 0, 16, 12, 0, 0, 6, 0, 0, 6}, {23, 0, 0, 16, 12, 0, 0, 6, 1, 1, 6},
};
/* 1.0.7 (the user, 29 Dec: only the Annual Tournament was ever built): NEW 1-3 from the user's sheet
 * ("Arena and ship challenges", Maktar Arena). Their rules, each the game's own way of it:
 *   weapon: the game's Lancer and Mini-Nuke challenges put their weapon in hand each tick of the run
 *     (hero_equip_item); the mod does the same through Item_Equip (hook_entry, 1.21), only when another is
 *     in hand. Shown on the page only when the weapon is owned, as the game shows those two.
 *   no hits: the game's Wrench Expert fails on Ratchet's health under its max (TEXT_YOUVE_BEEN_HIT, state
 *     10, its two tracked objects set). Any hit in the run fails it, one Overhealth (81-400) takes too
 *     (pool_damage notes it; the hit comes off Overhealth first as anywhere else): for the game's next tick
 *     the run is that slot's (+0x120 13, the slot's record the mod's) and, when Overhealth took all of the hit
 *     (the game's health still at its max), the game's health is 1 under its max for that tick, given back
 *     the next with the slot.
 *   time (1.0.9): the run stays the mod's slot (the boss bars and the ROUND panel, which shows the time: mk_time_text);
 *     at its limit the game's 60-kill check times it out (one tick in slot 5 with 60 s of frames, +1 by the game).
 *   The game's own Dodge Chainblade (12) and Wrench Expert (13) the same way: a hit Overhealth took all of leaves
 *     the game's health at its max, so for its next tick it is 1 under (given back the tick after).
 * A win on that same tick (the wave's end is read first) stays the mod's: the reward and the win are counted
 * 180 ticks later (state 4), the slot put back by then. */
#define MK_NOHIT 1
typedef struct {
    const char* name;
    int needs;   /* the game's challenge to beat first */
    int reward;
    int waves;
    const uint8_t (*rows)[11];
    int save;    /* its byte in g_mk_wins (the book of tiers): the Tournament's 0 from 0.0.55 */
    int weapon;  /* the only weapon, 0 any */
    int rule;    /* MK_NOHIT */
    int secs;    /* the time it has in seconds, 0 none */
} mk_challenge;
static const uint8_t MK_BLITZ[8][11] = {
    {6, 4, 0, 8, 12, 6, 0, 0, 0, 0, 6}, {3, 3, 4, 4, 6, 6, 0, 0, 0, 0, 6}, {0, 0, 0, 16, 12, 0, 0, 0, 0, 0, 6},
    {9, 5, 5, 5, 6, 0, 0, 0, 0, 0, 6}, {7, 4, 7, 4, 12, 6, 0, 0, 0, 0, 6}, {7, 7, 7, 7, 0, 6, 0, 0, 0, 0, 6},
    {10, 0, 6, 6, 0, 0, 0, 0, 0, 0, 6}, {9, 6, 8, 6, 12, 6, 0, 0, 1, 0, 6},
};
static const uint8_t MK_BOSSES[1][11] = {{0, 0, 0, 0, 6, 6, 0, 12, 1, 1, 0}};
static const uint8_t MK_SMACK[5][11] = {
    {6, 6, 0, 4, 0, 0, 0, 0, 0, 0, 6}, {0, 3, 3, 16, 6, 6, 0, 0, 0, 0, 6}, {12, 6, 0, 0, 0, 0, 0, 0, 0, 0, 6},
    {3, 3, 8, 8, 6, 6, 0, 0, 0, 0, 6}, {12, 12, 0, 16, 6, 6, 0, 0, 0, 0, 6},
};
static const mk_challenge MK[] = {
    {"Limited Weapon Damage Avoidance Challenge: The Blitz!", 0, 5000, 8, MK_BLITZ, 1, 26, MK_NOHIT, 0},                                   /* NEW 1: Blitz Gun, no hits */
    {"Timed Challenge: Kill Chainblade and the B2 Brawler in 90 seconds!", 6, 10000, 1, MK_BOSSES, 2, 0, 0, 90}, /* NEW 2: both, 1.5 min */
    {"Limited Weapon Challenge: Smackdown", 8, 4000, 5, MK_SMACK, 3, 53, 0, 0},                                          /* NEW 3: Walloper */
    {"The Annual Tournament", 10, 25000, 30, MK_TOURNAMENT, 0, 0, 0, 0},                       /* NEW 4 */
};
#define MK_N ((int)(sizeof MK / sizeof MK[0]))
static uint32_t g_mk_table, g_mk_ctrl, g_mk_block, g_mk_orig_rec;
static int32_t g_mk_name_id = -1;
static int g_mk_level = -2, g_mk_page, g_mk_run, g_mk_k, g_mk_built = -1, g_mk_try = -1000, g_mk_try_cur, g_mk_from;
static uint8_t g_mk_flag_orig, g_mk_swapped, g_mk_rl, g_mk_rr;
static int g_mk_lent = -1, g_mk_hp = -1, g_mk_lowered; /* 1.0.7: the slot lent, Ratchet's health last tick, the run's ticks, health lowered by 1 */
static uint32_t g_mk_lent_rec;
static openrac_rac2_Item_Equip g_mk_equip;

static uint32_t mk_flags(void) { return R(D->pb_spent - 0x90u); } /* g_game_flag_table */
static int mk_open(int k) { return k >= 0 && k < MK_N && rd8(mk_flags() + MK_SAVE[MK[k].needs]) != 0 && (!MK[k].weapon || owns(MK[k].weapon)); }
static uint32_t mk_level_addr(uint32_t a) { return g_api->relocate_level_data ? g_api->relocate_level_data(2, a) : a; }
/* The table: 14 pointers to records with the challenges' wave counts, near its v1.01 place. */
static uint32_t mk_find_table(void) {
    uint32_t c[3], a, end;
    int k, i;
    c[0] = mk_level_addr(0x1B1190u), c[1] = R(0x1B1190u), c[2] = 0x1B1190u;
    for (k = 0; k < 3; k++)
        for (a = c[k] - 0x400u, end = c[k] + 0x400u; a <= end; a += 4u) {
            for (i = 0; i < 14; i++) {
                uint32_t p = rd32(a + 4u * (uint32_t)i);
                if (!in_ram(p) || rd16(p) != MK_WAVES[i] || !in_ram(rd32(p + 4u))) break;
            }
            if (i == 14) return a;
        }
    return 0;
}
/* Slot MK_S's name id from arena_get_challenge_name_text: its lui/addiu gives the jump table, the
 * table the case, the case its "addiu v0, zero, id" (or ori). -1 when the code isn't as expected. */
static int32_t mk_name_id(void) {
    uint32_t f = MK_NAME_FN[D - DISCS], t = 0, hi = 0, c, w;
    int i, reg = -1;
    if (!in_ram(f) || rd32(f) >> 16 != 0x2C82u) return -1; /* sltiu v0, a0, 14 */
    for (i = 1; i < 8; i++) {
        w = rd32(f + 4u * (uint32_t)i);
        if (w >> 26 == 0xFu) reg = (int)(w >> 16 & 31), hi = w << 16;
        else if (w >> 26 == 9u && reg >= 0 && (int)(w >> 21 & 31) == reg) { t = hi + (uint32_t)(int32_t)(int16_t)(w & 0xFFFFu); break; }
    }
    if (!t) return -1;
    for (i = 0; i < 2; i++) {
        uint32_t tt = i ? mk_level_addr(t) : t;
        int j;
        if (!in_ram(tt)) continue;
        c = rd32(tt + 4u * MK_S);
        if (!in_ram(c)) continue;
        for (j = 0; j < 2; j++) {
            w = rd32(c + 4u * (uint32_t)j);
            if (w >> 16 == 0x2402u || w >> 16 == 0x3402u) return (int32_t)(w & 0xFFFFu);
        }
    }
    return -1;
}
/* The mod's record and rows, in a block of its guest_text space (written over), challenge k. */
static int mk_build(int k) {
    uint32_t rec, rows;
    int w, j;
    if (g_mk_built == k) return 1;
    if (!g_mk_block) {
        char s[720];
        for (j = 0; j < 719; j++) s[j] = "MaktarModChallenges#"[j % 20];
        s[719] = 0;
        if (!g_guest_text || !(g_mk_block = (uint32_t)g_guest_text(g_mod, s))) return 0;
        g_mk_block = (g_mk_block + 3u) & ~3u;
    }
    rec = g_mk_block, rows = rec + 24u;
    for (j = 0; j < 24; j += 4) wr32(rec + (uint32_t)j, rd32(g_mk_orig_rec + (uint32_t)j)); /* the slot's own, then the mod's */
    wr16(rec, (uint16_t)MK[k].waves), wr32(rec + 4u, rows), wr32(rec + 8u, (uint32_t)MK[k].needs), wr32(rec + 12u, (uint32_t)MK[k].reward);
    for (w = 0; w < MK[k].waves; w++) {
        uint32_t r = rows + 20u * (uint32_t)w;
        for (j = 0; j < 8; j++) wr16(r + 2u * (uint32_t)j, MK[k].rows[w][j]);
        wr8(r + 16u, MK[k].rows[w][8]), wr8(r + 17u, MK[k].rows[w][9]), wr8(r + 18u, MK[k].rows[w][10]), wr8(r + 19u, 0);
    }
    g_mk_built = k;
    return 1;
}
static void mk_unlend(uint32_t st) { /* 1.0.7: the slot lent for the game's check back, the run the mod's slot again */
    if (g_mk_lent < 0) return;
    if (g_level == 2 && g_mk_table) { /* a new level: its table and the run are gone */
        wr32(g_mk_table + 4u * (uint32_t)g_mk_lent, g_mk_lent_rec);
        if (in_ram(st) && (int16_t)rd16(st + 0x120u) == g_mk_lent) wr16(st + 0x120u, MK_S);
    }
    g_mk_lent = -1;
}
static void mk_lend(uint32_t st, int slot) { /* the run the game's slot for its next tick, on the mod's record */
    if (g_mk_lent >= 0) return;
    g_mk_lent = slot, g_mk_lent_rec = rd32(g_mk_table + 4u * (uint32_t)slot);
    wr32(g_mk_table + 4u * (uint32_t)slot, g_mk_block), wr16(st + 0x120u, (uint16_t)slot);
}
/* 1.0.9 (the user: the boss bars must show): the timed challenge runs in the mod's slot, whose HUD (the game's untimed
 * one) has the boss's health bar at the bottom left and the ROUND panel at the bottom right, and the ROUND panel
 * shows its time: the panel's text is sprintf(g_str_hud_round_name_format "%d/%d", wave, waves), so that format is
 * written as the seconds left (no %: sprintf copies it), as the game's 60-kill timer counts them (limit - frames / 60,
 * PAL 50), and its label (TEXT_ROUND) reads the game's own TEXT_TIME_LEFT; both put back when the run ends. The
 * format: level 2's data (v1.01 0x1B1430, v2.00 0x1B1450, PAL 0x1B14C0; 1.0.12: looked up by the v1.01 name first, as
 * the port catalogues level data), checked for "%d/%d" or "%d / %d", its 8 bytes kept and put back. */
static const uint32_t MK_ROUND_FMT[3] = {0x1B1430u, 0x1B1450u, 0x1B14C0u};
static const int32_t MK_TEXT_ROUND[3] = {0x2F60, 0x2DF6, 0xE85}, MK_TEXT_TIME_LEFT[3] = {0x2F63, 0x2DF9, 0xE88};
static uint32_t g_mk_fmt; /* the format while it carries the time, 0 none */
static uint8_t g_mk_fmt_orig[8]; /* its own bytes, put back */
static int g_mk_secs = -1;
static int mk_is_fmt(uint32_t a) { /* a printf format of two whole numbers and nothing else to fill: "%d/%d", "%d / %d",
                                    * "%2d/%2d" ... (1.0.16: the disc's
                                    * is "%2d/%2d", read from LEVEL2.WAD's program, which 1.0.12-1.0.15 never matched), 3 to 7 characters and its 0, the first a '%' */
    int k, d = 0;
    uint8_t c;
    if (rd8(a) != '%') return 0;
    for (k = 0; k < 8 && (c = rd8(a + (uint32_t)k)) != 0; k++) {
        if (c < 0x20 || c > 0x7E) return 0;
        if (c == '%') {
            while (k + 1 < 8 && rd8(a + (uint32_t)k + 1u) >= '0' && rd8(a + (uint32_t)k + 1u) <= '9') k++;
            if (k + 1 >= 8 || (rd8(a + (uint32_t)k + 1u) != 'd' && rd8(a + (uint32_t)k + 1u) != 'i')) return 0;
            k++, d++;
        }
    }
    return k >= 3 && k < 8 && d == 2;
}
static void mk_time_text(int secs) { /* -1: the game's own back */
    uint32_t a;
    int k, n = 0;
    char t[8];
    if (secs < 0) {
        if (g_mk_fmt && g_level == 2) for (k = 0; k < 8; k++) wr8(g_mk_fmt + (uint32_t)k, g_mk_fmt_orig[k]);
        g_mk_fmt = 0, g_mk_secs = -1;
        return;
    }
    if (!g_mk_fmt) {
        static int told = -9;
        int i;
        for (i = 0; i < 3 && !g_mk_fmt; i++) { /* the port's level data by the v1.01 name (as mk_find_table), the disc's own, raw */
            uint32_t c = i == 2 ? MK_ROUND_FMT[D - DISCS] : g_api->relocate_level_data ? g_api->relocate_level_data(2, i ? MK_ROUND_FMT[D - DISCS] : 0x1B1430u) : 0;
            for (a = c; in_ram(c) && !g_mk_fmt && a - c <= 0x400u; a += 4u) /* nearest first, out to 0x400 each way */
                if (mk_is_fmt(a)) g_mk_fmt = a;
                else if (mk_is_fmt(c - (a - c))) g_mk_fmt = c - (a - c);
        }
        if (!g_mk_fmt) {
            if (told != g_level) { /* what is there, to find it next time */
                char b[96];
                uint32_t c = g_api->relocate_level_data ? g_api->relocate_level_data(2, 0x1B1430u) : 0;
                int m = sappend(b, 0, sizeof b, "Maktar: the ROUND panel's format not found (no time shown there); at "), j;
                told = g_level, put_hex(b, &m, c), m = sappend(b, m, sizeof b, ":");
                for (j = 0; j < 8 && in_ram(c); j++) b[m++] = ' ', put_hex(b, &m, rd8(c + (uint32_t)j));
                b[m] = 0, log_(b, 0);
            }
            return;
        }
        {
            char b[64];
            int m = sappend(b, 0, sizeof b, "Maktar: the ROUND panel's format at "), j;
            put_hex(b, &m, g_mk_fmt), m = sappend(b, m, sizeof b, ": ");
            for (j = 0; j < 8 && rd8(g_mk_fmt + (uint32_t)j); j++) b[m++] = (char)rd8(g_mk_fmt + (uint32_t)j);
            b[m] = 0, log_(b, 0);
        }
        for (k = 0; k < 8; k++) g_mk_fmt_orig[k] = rd8(g_mk_fmt + (uint32_t)k);
    }
    if (secs == g_mk_secs) return;
    g_mk_secs = secs, put_int(t, &n, secs > 99 ? 99 : secs), t[n] = 0;
    for (k = 0; k <= n; k++) wr8(g_mk_fmt + (uint32_t)k, (uint8_t)t[k]);
}
static void mk_restore(void) {
    mk_unlend(g_mk_ctrl ? rd32(g_mk_ctrl + 0x68u) : 0);
    mk_time_text(-1);
    if (!g_mk_swapped) return;
    if (g_level == 2 && g_mk_table) wr32(g_mk_table + 4u * MK_S, g_mk_orig_rec);
    wr8(mk_flags() + MK_SAVE[MK_S], g_mk_flag_orig);
    g_mk_swapped = 0, g_mk_page = 0, g_mk_run = 0;
}
static int mk_show(int k) { /* challenge k in the slot */
    if (!g_mk_table || !mk_build(k)) return 0;
    if (!g_mk_swapped) g_mk_flag_orig = rd8(mk_flags() + MK_SAVE[MK_S]), g_mk_swapped = 1;
    wr32(g_mk_table + 4u * MK_S, g_mk_block);
    wr8(mk_flags() + MK_SAVE[MK_S], g_mk_wins[MK[k].save]);
    g_mk_k = k;
    return 1;
}
static int mk_next(int from, int step) {
    int k;
    for (k = from + step; k >= 0 && k < MK_N; k += step)
        if (mk_open(k)) return k;
    return -1;
}
/* Pad (before the game reads it): the page's Right and Left (d-pad, left stick), the game kept from them. */
static void maktar_pad(uint8_t* report, int size) {
    uint32_t st;
    int right, left, er, el;
    if (g_level != 2 || !g_mk_ctrl || rd8(g_mk_ctrl + 0x20u) != 7 || !in_ram(st = rd32(g_mk_ctrl + 0x68u))) { g_mk_rr = g_mk_rl = 0; return; }
    right = !(report[0] & 0x20u) || (size >= 6 && report[4] > 0xC0u);
    left = !(report[0] & 0x80u) || (size >= 6 && report[4] < 0x40u);
    er = right && !g_mk_rr, el = left && !g_mk_rl;
    g_mk_rr = (uint8_t)right, g_mk_rl = (uint8_t)left;
    if (!g_mk_page) {
        if (er) g_mk_try = g_now, g_mk_try_cur = (int16_t)rd16(st + 0x118u);
        return;
    }
    report[0] |= 0xA0u; /* the game's own Right and Left: none on the page */
    if (size >= 6) report[4] = 0x80u;
    if (er && mk_next(g_mk_k, 1) >= 0) mk_show(mk_next(g_mk_k, 1));
    else if (el && mk_next(g_mk_k, -1) >= 0) mk_show(mk_next(g_mk_k, -1));
    else if (el) { /* back to the game's last */
        mk_restore();
        wr16(st + 0x118u, (uint16_t)g_mk_from), wr16(st + 0x11Au, 15);
    }
}
static void maktar_tick(void) {
    uint32_t m, end, st;
    int state;
    g_mk_nohit = 0; /* set again below while a no-hit run is on (read by pool_damage in the game's next tick) */
    if (g_level != g_mk_level) { /* a new level: the flag put back (the level's table is gone) */
        mk_restore();
        g_mk_level = g_level, g_mk_ctrl = 0, g_mk_table = 0, g_mk_built = -1, g_mk_name_id = -1;
        if (g_level == 2) {
            g_mk_table = mk_find_table();
            g_mk_orig_rec = g_mk_table ? rd32(g_mk_table + 4u * MK_S) : 0;
            g_mk_name_id = mk_name_id();
            log_(g_mk_table ? (g_mk_name_id >= 0 ? "Maktar: challenge table and slot name found" : "Maktar: challenge table found, slot name not (the slot's own name shows)")
                            : "Maktar: no challenge table: no mod challenges", 0);
        }
    }
    if (g_level != 2 || !g_mk_table) return;
    if (!g_mk_ctrl || rd16(g_mk_ctrl + 0xAAu) != MK_CLASS) {
        g_mk_ctrl = 0;
        for (m = moby_base(), end = moby_end(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
            if (rd16(m + 0xAAu) == MK_CLASS && rd8(m + 0x20u) < 0x80u) { g_mk_ctrl = m; break; }
        if (!g_mk_ctrl) { mk_restore(); return; }
    }
    st = rd32(g_mk_ctrl + 0x68u), state = rd8(g_mk_ctrl + 0x20u);
    if (!in_ram(st)) return;
    if (g_mk_lowered) { /* the point taken for the game's check, given back */
        if ((int32_t)rd32(D->hero + 0x24CCu) > 0) wr32(D->hero + 0x24CCu, rd32(D->hero + 0x24CCu) + 1u);
        g_mk_lowered = 0;
    }
    if (!g_mk_run) { /* 1.0.7 (the user): the game's own no-hit challenges, Dodge Chainblade (12) and Wrench Expert (13): a hit
                      * Overhealth took all of fails them too (the game's check, health under its max, sees 1 under it) */
        int ch = (int16_t)rd16(st + 0x120u), hp = (int32_t)rd32(D->hero + 0x24CCu), mx = (int32_t)rd32(oh_max_at()); /* the max health (g_player_stats +0, the arena's g_current_map_index[4]) */
        g_mk_nohit = state == 8 && (ch == 12 || ch == 13);
        if (g_mk_nohit && g_mk_was_hit && hp >= mx && hp > 0)
            wr32(D->hero + 0x24CCu, (uint32_t)(mx - 1)), g_mk_lowered = 1, log_("Maktar: Overhealth took a hit in the game's no-hit challenge: the game's own fail", 0);
        g_mk_was_hit = 0;
    }
    mk_unlend(st); /* a slot is lent for one tick only */
    if (g_mk_run) { /* the run: to its end (back at the menu, or out) */
        const mk_challenge* c = &MK[g_mk_k];
        g_mk_nohit = state == 8 && (c->rule & MK_NOHIT);
        if (state == 8) {
            int hp = (int32_t)rd32(D->hero + 0x24CCu), mx = (int32_t)rd32(oh_max_at()); /* the max health (g_player_stats +0, the arena's g_current_map_index[4]) */
            if (c->weapon && g_mk_equip && (int32_t)rd32(D->hero + 0x1248u) != c->weapon && owns(c->weapon)) g_mk_equip(c->weapon);
            if ((c->rule & MK_NOHIT) && (g_mk_was_hit || (g_mk_hp >= 0 && hp < g_mk_hp)) && hp > 0) {
                if (hp >= mx) wr32(D->hero + 0x24CCu, (uint32_t)(mx - 1)), g_mk_lowered = 1; /* the hit all Overhealth's: the game's check sees one */
                mk_lend(st, 13);
                log_("Maktar: hit in a no-hit challenge: the game's own fail", 0);
            }
            if (c->secs && rd8(g_mk_ctrl + 0xBEu) & 1u) { /* in the state (its first tick done): the time on the ROUND panel, the time out */
                int F = D == &DISCS[2] ? 50 : 60, f = (int32_t)rd32(st + 0xD4u);
                if (f >= c->secs * F) wr32(st + 0xD4u, (uint32_t)(60 * F)), mk_lend(st, 5); /* the 60-kill slot's next tick: +1, its time out */
                else mk_time_text(c->secs - (f + 1) / F);
            }
            g_mk_hp = hp;
        } else g_mk_hp = -1;
        if (state != 8) mk_time_text(-1);
        g_mk_was_hit = 0;
        if (state == 4 || state == 6 || state == 7) {
            g_mk_wins[MK[g_mk_k].save] = rd8(mk_flags() + MK_SAVE[MK_S]);
            g_mk_run = 0;
            if (state == 7) g_mk_page = 1, wr16(st + 0x118u, MK_S); /* back on its page */
            else mk_restore();
        }
        return;
    }
    if (state != 7) {
        if (g_mk_page && state == 8 && (int16_t)rd16(st + 0x120u) == MK_S) g_mk_page = 0, g_mk_run = 1;
        else mk_restore();
        return;
    }
    if (!g_mk_page && g_mk_try > -1000 && g_now - g_mk_try >= 1 && SE_UP(SED_MAKTAR)) {
        if (g_now - g_mk_try <= 4 && (int16_t)rd16(st + 0x118u) == g_mk_try_cur && rd16(st + 0x11Au) == 0) {
            int k = mk_next(-1, 1);
            if (k >= 0 && mk_show(k)) {
                g_mk_from = g_mk_try_cur, g_mk_page = 1;
                wr16(st + 0x118u, MK_S), wr16(st + 0x11Au, 15);
            }
            g_mk_try = -1000;
        } else if (g_now - g_mk_try > 4 || (int16_t)rd16(st + 0x118u) != g_mk_try_cur) g_mk_try = -1000;
    }
    if (g_mk_page) {
        wr16(st + 0x118u, MK_S);
        if (rd16(st + 0x11Au) < 2) wr16(st + 0x11Au, 2); /* the game's cursor held */
    }
}
static int32_t mk_text_hook(int32_t id) {
    if (g_mk_fmt && id == MK_TEXT_ROUND[D - DISCS] && g_text_original) return g_text_original(MK_TEXT_TIME_LEFT[D - DISCS]);
    if ((g_mk_page || g_mk_run) && g_mk_name_id >= 0 && id == g_mk_name_id && g_guest_text)
        return (int32_t)g_guest_text(g_mod, MK[g_mk_k].name);
    return 0;
}
