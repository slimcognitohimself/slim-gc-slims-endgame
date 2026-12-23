/* --- NG++ -> Slim's Endgame (0.0.61, the user, 17 Dec) ------------------------------------------- *
 * NG++ (openrac-mods ng-plus-plus 0.6.23) keeps each save's tiers in tiers.txt in its data folder:
 * a marker line ("ngpp-tiers 4"; none = layout 1, 2, 3 older), then a line a save: its clock (16 hex
 * digits, memory order), a space, 56 level bytes (hex): the steps taken in the low 7 bits, 0x80 once
 * NG++ counts the weapon's XP. Item 55 is the armour's tier, 54 the ship's. With NG++ off, the first
 * time a save NG++ has a record of is played (after the difficulty), the mod asks (the user's text)
 * whether to refund it: every bought weapon step (NG++'s price(): from the Mega's row price, its
 * ladders), every armour tier (price(NoExp) from 600,000) in bolts, every ship tier (80 + 40 a tier)
 * in raritanium; and each weapon's NG++ XP (the goals of its steps by XP taken, and its count now
 * when NG++ counted it: the game's own, << 5) pooled per save (g_txp, top bit set: unused since
 * 0.12.0, so old values without it are left alone). A pool goes into the weapon's XP toward its
 * next tier by XP once it is tiered (Hyper bought), as far as each goal, the rest on to the next
 * (tiers_xp), x0.8 in Hardcore (its tier XP rate: the pool was earned at 100%). Asked once a save
 * (the record's byte TREC - 2, bit 7). */
static int g_ngpp_on;           /* NG++ is loaded (check_order) */
#define NGPP_MAX 64
static uint8_t g_ngpp_clock[NGPP_MAX][8], g_ngpp_lv[NGPP_MAX][56];
static int g_ngpp_n = -1; /* -1 not read yet */
#define NGPP_POOL 0x80000000u

enum { NK_FOUR, NK_TWO, NK_NOEXP, NK_PLAIN, NK_SINGLE, NK_RYNO, NK_NONE };
static int ngpp_kind(int item) {
    switch (item) {
    case 22: case 23: case 24: case 25: case 26: case 27: case 28: case 29: case 30: case 31: case 32: case 37: case 41: case 42: case 45: return NK_FOUR;
    case 12: case 14: case 18: case 53: return NK_TWO;
    case 17: return NK_NOEXP;
    case 9: case 16: return NK_PLAIN; /* the Clank Zapper, the Sheepinator: the plain tiers, no Mega */
    case 43: return NK_SINGLE;
    case 44: return NK_RYNO;
    }
    return NK_NONE;
}
/* Each step's XP goal (>> 5, before the RYNO II's and the Zodiac's x5); 0 a bought step. */
static const int32_t NG_TIERS[8] = {0, 8000, 0, 12000, 0, 16000, 0, 24000};
static const int32_t NG_TWO[8] = {6000, 8000, 0, 12000, 0, 16000, 0, 24000};
static const int32_t NG_ZODIAC[12] = {7500, 0, 10000, 0, 10000, 0, 15000, 0, 20000, 0, 30000, 0};
static const int32_t NG_RYNO[12] = {7500, 0, 8750, 0, 10000, 0, 15000, 0, 20000, 0, 30000, 0};
static int ngpp_steps(int k) { return k == NK_SINGLE || k == NK_RYNO ? 12 : k == NK_NONE ? 0 : 8; }
static int32_t ngpp_exp(int k, int n) { /* 0: bought */
    if (n < 0 || n >= ngpp_steps(k) || k == NK_NOEXP) return 0;
    return k == NK_SINGLE ? NG_ZODIAC[n] * 5 : k == NK_RYNO ? NG_RYNO[n] * 5 : k == NK_TWO ? NG_TWO[n] : NG_TIERS[n];
}
static int32_t ngpp_round(double x) { /* two leading digits and a half: 562,500 is 565,000 */
    double u = 5.0;
    while (x >= u * 200.0) u *= 10.0;
    return (int32_t)((int64_t)(x / u + 0.5) * (int64_t)u);
}
/* NG++'s price() of the step at `level` (bought ones only), from the Mega price `mega` (0 none). */
static int32_t ngpp_price(int k, int level, int32_t mega) {
    static const float TIMES[4] = {1.5f, 2.5f, 4.0f, 6.0f}, RYNO[6] = {6, 8, 10, 16, 25, 40},
                       EVERY[8] = {1.5f, 2.0f, 2.5f, 3.25f, 4.0f, 5.0f, 6.0f, 9.0f};
    int32_t base, last;
    int n, bought = k == NK_TWO ? 1 : 0;
    if (level < 0 || level >= ngpp_steps(k) || ngpp_exp(k, level)) return 0;
    base = mega <= 0 ? 1500000 : mega < 150000 ? 150000 : mega;
    last = mega > 0 ? mega : base;
    if (k == NK_SINGLE || k == NK_RYNO) {
        base = mega <= 0 ? 1000000 : base < 1000000 ? 1000000 : base;
        if (last < base) last = base;
    }
    for (n = 0; n <= level; n++) {
        float times;
        int32_t next;
        if (ngpp_exp(k, n)) continue;
        times = k == NK_NOEXP ? EVERY[n] : (k == NK_SINGLE || k == NK_RYNO) ? RYNO[bought < 6 ? bought : 5] : TIMES[bought < 4 ? bought : 3];
        bought++;
        next = ngpp_round((double)base * times);
        if (next <= last) {
            int32_t risen = ngpp_round((double)last * 1.1);
            next = risen > last ? risen : last + 5000;
        }
        last = next;
    }
    return last;
}
/* The Mega's price: the row of the version NG++ takes it from (Four 2, Two and NoExp 1, the Zodiac
 * and the RYNO II 0), up the item's rows to its first (+0x4C), down to it (+0x4A); 0 none. */
static int32_t ngpp_mega(int item, int k) {
    int version = k == NK_FOUR ? 2 : (k == NK_TWO || k == NK_NOEXP) ? 1 : (k == NK_SINGLE || k == NK_RYNO) ? 0 : -1, n;
    uint32_t r;
    int32_t p;
    if (version < 0 || !g_table) return 0;
    r = g_table + (uint32_t)item * ROW_BYTES;
    for (n = 0; n < 8 && (int16_t)rd16(r + 0x4C) > 0; n++) r = g_table + (uint32_t)(int16_t)rd16(r + 0x4C) * ROW_BYTES;
    for (n = 0; n < version && (int16_t)rd16(r + 0x4A) > 0; n++) r = g_table + (uint32_t)(int16_t)rd16(r + 0x4A) * ROW_BYTES;
    if (rd8(r + ROW_VERSION) != version) return 0;
    p = (int32_t)rd32(r + 0x80);
    return p > 0 ? p : 0;
}
static int ngpp_hex(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
/* The level bytes of layouts 1-3 as layout 4's (NG++'s migrate_book). */
static uint8_t ngpp_ryno(uint8_t v, int layout) {
    int s = v & 0x80, l = v & 0x7F;
    if (layout < 2) l = l < 2 ? l : l == 2 ? 2 : l - 1;
    if (layout < 4) l = l < 2 ? l : l + 2;
    return (uint8_t)(l | s);
}
static uint8_t ngpp_zodiac(uint8_t v, int layout) { int l = v & 0x7F; return layout < 3 && l ? (uint8_t)((l + 3) | (v & 0x80)) : v; }
static void ngpp_read(const char* tbook_path) {
    static char text[12288];
    char path[560];
    FILE* f;
    int n, at, layout = 1;
    g_ngpp_n = 0;
    if (!other_mods_path(tbook_path, "ng-plus-plus", path, sizeof path)) return;
    for (n = 0; path[n]; n++) {}
    for (; n > 0 && path[n - 1] != '/' && path[n - 1] != '\\'; n--) {}
    path[n] = 0, n = sappend(path, n, sizeof path, "tiers.txt"), path[n] = 0;
    if (!(f = fopen(path, "rb"))) return;
    n = (int)fread(text, 1, sizeof text - 1, f);
    fclose(f);
    text[n < 0 ? 0 : n] = 0;
    for (at = 0; at < n;) {
        int e = at, len, k;
        while (e < n && text[e] != '\n') e++;
        len = e - at - (e > at && text[e - 1] == '\r');
        if (len == 12 && text[at] == 'n' && text[at + 11] >= '2' && text[at + 11] <= '4') layout = text[at + 11] - '0';
        if (len == 16 + 1 + 112 && text[at + 16] == ' ' && g_ngpp_n < NGPP_MAX) {
            int ok = 1;
            for (k = 0; k < 8 && ok; k++) {
                int h = ngpp_hex(text[at + 2 * k]), l = ngpp_hex(text[at + 2 * k + 1]);
                ok = h >= 0 && l >= 0, g_ngpp_clock[g_ngpp_n][k] = (uint8_t)(h * 16 + l);
            }
            for (k = 0; k < 56 && ok; k++) {
                int h = ngpp_hex(text[at + 17 + 2 * k]), l = ngpp_hex(text[at + 18 + 2 * k]);
                ok = h >= 0 && l >= 0, g_ngpp_lv[g_ngpp_n][k] = (uint8_t)(h * 16 + l);
            }
            if (ok) g_ngpp_n++;
        }
        at = e + 1;
    }
    for (n = 0; n < g_ngpp_n; n++) g_ngpp_lv[n][44] = ngpp_ryno(g_ngpp_lv[n][44], layout), g_ngpp_lv[n][43] = ngpp_zodiac(g_ngpp_lv[n][43], layout);
    log_(g_ngpp_n ? "NG++'s book of tiers read" : "NG++'s book of tiers: no saves", 0);
}
/* The save in play's levels, or 0: by the clock it had as it was loaded (0.0.62: the game stamps a
 * new one as its level starts, so by the prompt the clock in memory is one NG++ never kept), or the
 * clock now. */
static const uint8_t* ngpp_record(void) {
    int i, k, c;
    if (g_ngpp_n < 0) ngpp_read(g_tbook_path);
    for (c = 0; c < 2; c++)
        for (i = g_ngpp_n - 1; i >= 0; i--) {
            for (k = 0; k < 8 && g_ngpp_clock[i][k] == (c ? rd8(D->clock + (uint32_t)k) : g_load_clock[k]); k++) {}
            if (k == 8) {
                for (k = 0; k < 56 && !(g_ngpp_lv[i][k] & 0x7F); k++) {}
                return k < 56 ? g_ngpp_lv[i] : 0;
            }
        }
    return 0;
}
static int ngpp_due(void) {
    if (g_ngpp_on || g_ngpp_asked || !g_mode || !g_tbook_path[0]) return 0;
    if (ngpp_record()) return 1;
    if (g_ngpp_n > 0) log_("NG++'s book has no tiers for this save", 0);
    return 0;
}
static void ngpp_refund(void) {
    const uint8_t* lv = ngpp_record();
    int64_t bolts = 0, rar = 0;
    int w, t, pools = 0;
    char b[160];
    int m = 0;
    if (!lv) return;
    for (w = 0; w < TIER_WEAPONS; w++) {
        int item = TW[w].item, k = ngpp_kind(item), l = lv[item] & 0x7F, n;
        int32_t mega = ngpp_mega(item, k);
        int64_t xp = 0;
        if (k == NK_NONE || !l) continue;
        if (l > ngpp_steps(k)) l = ngpp_steps(k);
        for (n = 0; n < l; n++) {
            bolts += ngpp_price(k, n, mega);
            xp += (int64_t)ngpp_exp(k, n) << 5;
        }
        if ((lv[item] & 0x80) && k != NK_NOEXP && !tiered(item)) xp += (int32_t)rd32(R(D->exp) + 4u * (uint32_t)item); /* its count since the last step */
        if (xp > 0) {
            if (g_txp[item] & NGPP_POOL) xp += g_txp[item] & 0x7FFFFFFF;
            if (xp > 0x7FFFFFFF) xp = 0x7FFFFFFF;
            g_txp[item] = (int32_t)(NGPP_POOL | (uint32_t)xp), pools++;
        }
    }
    for (t = 1; t <= (lv[55] & 0x7F) && t <= 8; t++) bolts += ngpp_price(NK_NOEXP, t - 1, 600000); /* the armour */
    for (t = 1; t <= (lv[54] & 0x7F) && t <= 8; t++) rar += 80 + 40 * (t - 1);                     /* the ship */
    if (bolts > 0x7FFFFFFF) bolts = 0x7FFFFFFF;
    if (bolts && g_api->bolts) g_api->bolts((int32_t)bolts);
    if (rar) wr32(R(D->progress) + 4u, rd32(R(D->progress) + 4u) + (uint32_t)rar);
    m = sappend(b, m, sizeof b, "NG++ refund: "), put_int(b, &m, (int)bolts), m = sappend(b, m, sizeof b, " bolts, ");
    put_int(b, &m, (int)rar), m = sappend(b, m, sizeof b, " raritanium, XP kept for "), put_int(b, &m, pools);
    m = sappend(b, m, sizeof b, " weapons"), b[m] = 0;
    log_(b, 0);
}
/* tiers_xp: a pool into the XP toward the tier's goal (`goal` >> 5), x0.8 in Hardcore. */
static void ngpp_feed(int item, uint32_t exp_at, int32_t goal) {
    int64_t pool, need, avail, give, used;
    if (!(g_txp[item] & NGPP_POOL)) return;
    pool = g_txp[item] & 0x7FFFFFFF;
    need = ((int64_t)goal << 5) - (int32_t)rd32(exp_at);
    if (need <= 0) return;
    avail = g_mode == 2 ? pool * 4 / 5 : pool;
    give = avail < need ? avail : need;
    used = g_mode == 2 ? (give * 5 + 3) / 4 : give;
    if (used > pool) used = pool;
    wr32(exp_at, rd32(exp_at) + (uint32_t)give);
    pool -= used;
    g_txp[item] = pool > 0 && give > 0 ? (int32_t)(NGPP_POOL | (uint32_t)pool) : 0;
}
