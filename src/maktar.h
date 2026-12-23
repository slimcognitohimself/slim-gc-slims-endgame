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
typedef struct {
    const char* name;
    int needs;   /* the game's challenge to beat first */
    int reward;
    int waves;
    const uint8_t (*rows)[11];
} mk_challenge;
static const mk_challenge MK[] = {
    {"The Annual Tournament", 10, 15000, 30, MK_TOURNAMENT}, /* NEW 4 */
};
#define MK_N ((int)(sizeof MK / sizeof MK[0]))
static uint32_t g_mk_table, g_mk_ctrl, g_mk_block, g_mk_orig_rec;
static int32_t g_mk_name_id = -1;
static int g_mk_level = -2, g_mk_page, g_mk_run, g_mk_k, g_mk_built = -1, g_mk_try = -1000, g_mk_try_cur, g_mk_from;
static uint8_t g_mk_flag_orig, g_mk_swapped, g_mk_rl, g_mk_rr;

static uint32_t mk_flags(void) { return R(D->pb_spent - 0x90u); } /* g_game_flag_table */
static int mk_open(int k) { return k >= 0 && k < MK_N && rd8(mk_flags() + MK_SAVE[MK[k].needs]) != 0; }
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
static void mk_restore(void) {
    if (!g_mk_swapped) return;
    if (g_level == 2 && g_mk_table) wr32(g_mk_table + 4u * MK_S, g_mk_orig_rec);
    wr8(mk_flags() + MK_SAVE[MK_S], g_mk_flag_orig);
    g_mk_swapped = 0, g_mk_page = 0, g_mk_run = 0;
}
static int mk_show(int k) { /* challenge k in the slot */
    if (!g_mk_table || !mk_build(k)) return 0;
    if (!g_mk_swapped) g_mk_flag_orig = rd8(mk_flags() + MK_SAVE[MK_S]), g_mk_swapped = 1;
    wr32(g_mk_table + 4u * MK_S, g_mk_block);
    wr8(mk_flags() + MK_SAVE[MK_S], g_mk_wins[k]);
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
    if (g_mk_run) { /* the run: to its end (back at the menu, or out) */
        if (state == 4 || state == 6 || state == 7) {
            g_mk_wins[g_mk_k] = rd8(mk_flags() + MK_SAVE[MK_S]);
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
    if (!g_mk_page && g_mk_try > -1000 && g_now - g_mk_try >= 1) {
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
    if ((g_mk_page || g_mk_run) && g_mk_name_id >= 0 && id == g_mk_name_id && g_guest_text)
        return (int32_t)g_guest_text(g_mod, MK[g_mk_k].name);
    return 0;
}
