/* Slim's Endgame 1.0.3: weapon XP counts repeat kills per run (the user, 27 Dec). Included after runstats.h.
 *
 * The game pays a kill's XP as the enemy's XP (moby +0xB6) times a share by how many times that placed
 * enemy (moby id +0xB2) was killed on its planet before: SetDeathBits through stat_scale_by_nibble_lookup,
 * the count in g_moby_nibble_table (0x400 bytes a planet, a nibble an id: bits 0-2 the count, bit 3 picks
 * the harsher table). The counts are the save's and no new Challenge Mode clears them, so each run pays
 * less. From Challenge Mode 1 on, a kill's weapon XP is paid by this run's count instead when that is
 * lower: the mod keeps its own count per run (runkills.bin, a record per save clock, as runstats.bin),
 * from 0 at a new run. Ratchet's XP, bolts and the game's counts stay as the game has them. A save the
 * book has no record of (an existing playthrough) counts from its load, so a kill never pays less than
 * the game would. Only a kill whose XP went to one weapon in exactly the game's amount is changed (not
 * the arenas' set rewards or a split reward). */

#define RK_BYTES (28 * 0x400)  /* this run's counts, laid out as the game's table */
#define RK_MAX 8               /* records kept (saves), the oldest dropped */
#define RK_ENC 6144            /* a record's packed bytes at most: past it the rest counts 0 */
static const uint32_t RK_NIB[3] = {0x19B4A8u, 0x19B4A8u, 0x19B528u}; /* g_moby_nibble_table (stat_scale_by_nibble_lookup, each disc's) */
static const uint8_t RK_TABLE[2][8] = {{100, 50, 40, 30, 25, 20, 15, 10}, {100, 30, 10, 10, 10, 10, 10, 10}}; /* the game's, all discs */
static uint8_t g_rk[RK_BYTES];
static uint8_t g_rk_book[RK_MAX][8 + 2 + RK_ENC]; /* clock, u16 packed length, packed counts */
static int g_rk_n = -1;
static uint32_t g_rk_at; /* the killed enemy's byte in the game's table, 0 none */
static int g_rk_odd, g_rk_game, g_rk_harsh, g_rk_idx, g_rk_kills; /* +0x7F: SetDeathBits adds 1 to it as it counts the kill */
static int32_t g_rk_expect, g_rk_pay; /* the game's XP for this kill, and this run's */

static void rk_file(int write) {
    FILE* f = tbook_open("runkills.bin", write ? "wb" : "rb", 0);
    char m[4];
    int k;
    if (!write) g_rk_n = 0;
    if (!f) return;
    if (write) {
        fwrite("SEK1", 1, 4, f);
        for (k = 0; k < g_rk_n; k++) fwrite(g_rk_book[k], 10u + (g_rk_book[k][8] | g_rk_book[k][9] << 8), 1, f);
    } else if (fread(m, 1, 4, f) == 4 && m[0] == 'S' && m[1] == 'E' && m[2] == 'K' && m[3] == '1') {
        while (g_rk_n < RK_MAX && fread(g_rk_book[g_rk_n], 10, 1, f) == 1) {
            int len = g_rk_book[g_rk_n][8] | g_rk_book[g_rk_n][9] << 8;
            if (len > RK_ENC || (len && fread(g_rk_book[g_rk_n] + 10, (size_t)len, 1, f) != 1)) break;
            g_rk_n++;
        }
    }
    fclose(f);
}
/* packed: a non-zero byte as it is, a run of zeros as 0 and its length (1-255) */
static int rk_pack(uint8_t* out) {
    int i = 0, n = 0;
    while (i < RK_BYTES && n < RK_ENC - 1) {
        if (g_rk[i]) out[n++] = g_rk[i++];
        else {
            int run = 0;
            while (i < RK_BYTES && !g_rk[i] && run < 255) i++, run++;
            out[n++] = 0, out[n++] = (uint8_t)run;
        }
    }
    return n;
}
static void rk_unpack(const uint8_t* in, int len) {
    int i = 0, n = 0;
    for (i = 0; i < RK_BYTES; i++) g_rk[i] = 0;
    for (i = 0; n < len && i < RK_BYTES;) {
        if (in[n]) g_rk[i++] = in[n++];
        else if (n + 1 < len) i += in[n + 1], n += 2;
        else break;
    }
}
static int rk_find(const uint8_t* clock) {
    int i, k;
    for (i = g_rk_n - 1; i >= 0; i--) {
        for (k = 0; k < 8 && g_rk_book[i][k] == clock[k]; k++) {}
        if (k == 8) return i;
    }
    return -1;
}
/* tiers_clock's cases: 1 a save loaded (its record, else from 0), 2 the same game saved (kept), 0 / 3 / 4 from 0 */
static void rk_clock(int how, const uint8_t* clock, int zero) {
    uint8_t enc[RK_ENC];
    int i, k, len, any = 0;
    if (g_rk_n < 0) rk_file(0);
    if (how == 1) {
        i = rk_find(clock);
        if (i >= 0) rk_unpack(g_rk_book[i] + 10, g_rk_book[i][8] | g_rk_book[i][9] << 8);
        else rk_unpack(0, 0);
        return; /* as it was kept */
    }
    if (how != 2) rk_unpack(0, 0);
    if (zero) return;
    for (k = 0; k < RK_BYTES && !any; k++) any = g_rk[k] != 0;
    i = rk_find(clock);
    if (!any && i < 0) return;
    len = rk_pack(enc);
    if (i < 0) {
        if (g_rk_n == RK_MAX) { /* full: the oldest goes */
            for (k = 1; k < RK_MAX; k++) copy_bytes(g_rk_book[k - 1], g_rk_book[k], sizeof g_rk_book[0]);
            g_rk_n--;
        }
        i = g_rk_n++;
    }
    copy_bytes(g_rk_book[i], clock, 8);
    g_rk_book[i][8] = (uint8_t)len, g_rk_book[i][9] = (uint8_t)(len >> 8);
    copy_bytes(g_rk_book[i] + 10, enc, (uint32_t)len);
    rk_file(1);
}

/* Before the game's SetDeathBits: what it will pay for this kill, and what this run's count pays. */
static void rk_before(uint32_t moby) {
    int map, id, run, nib, count;
    g_rk_at = 0;
    if (cycle() < 1 || !in_ram(moby) || (rd8(moby + 0xB1) & 0x80)) return;
    id = (int16_t)rd16(moby + 0xB2), map = (int32_t)rd32(R(D->map));
    if (id < 0 || id >= 0x800 || map < 0 || map >= 28) return;
    g_rk_at = R(RK_NIB[D - DISCS]) + (uint32_t)map * 0x400u + (uint32_t)(id >> 1);
    if (!in_ram(g_rk_at)) { g_rk_at = 0; return; }
    g_rk_odd = id & 1, g_rk_idx = map * 0x400 + (id >> 1);
    nib = g_rk_odd ? rd8(g_rk_at) >> 4 : rd8(g_rk_at) & 15;
    g_rk_game = nib & 7, g_rk_harsh = (nib & 8) != 0;
    run = g_rk_odd ? g_rk[g_rk_idx] >> 4 : g_rk[g_rk_idx] & 15;
    count = (int16_t)rd16(moby + 0xB6), g_rk_kills = rd8(moby + 0x7F);
    g_rk_expect = RK_TABLE[g_rk_harsh][g_rk_game] * count / 100;
    g_rk_pay = run < g_rk_game ? RK_TABLE[g_rk_harsh][run] * count / 100 : g_rk_expect;
}
/* xp_after: the game's weapon XP for the kill (one weapon, the game's amount) raised to this run's. 1.0.5: the
 * game adds its catch-up on top (SetDeathBits: reward + (g_player_stats.missed_experience + 49) / 50), so the
 * weapon's share is the game's reward or more; only the reward part is raised (to 1.0.4 an exact match was
 * asked, so any catch-up left the kill at the save's count: 10% of its XP for an enemy killed seven times). */
static void rk_raise(int64_t* w) {
    int i, one = -1;
    if (!g_rk_at || g_rk_pay <= g_rk_expect) return;
    for (i = 0; i < ITEM_COUNT; i++)
        if (w[i] > 0) {
            if (one >= 0) return;
            one = i;
        }
    if (one >= 0 && w[one] >= g_rk_expect) w[one] += g_rk_pay - g_rk_expect;
}
/* After it: this run's count, when the game counted the kill (its own count stops at 7) */
static void rk_after(uint32_t moby) {
    int run;
    uint8_t* b = &g_rk[g_rk_idx];
    if (!g_rk_at) return;
    g_rk_at = 0;
    if (!in_ram(moby) || rd8(moby + 0x7F) == (uint8_t)g_rk_kills) return; /* SetDeathBits didn't count it */
    run = g_rk_odd ? *b >> 4 : *b & 15;
    if (run < 7) *b = (uint8_t)(g_rk_odd ? *b + 16 : *b + 1);
}
