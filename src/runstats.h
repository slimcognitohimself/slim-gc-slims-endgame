/* Slim's Endgame 0.0.84: a playthrough's stats, Deathless, and the Hardcore / Deathless rewards (the user's
 * request, 23 Dec). Included by slims_endgame.c after endgame.h. 0.0.94 (the user, 23 Dec): Deathless is no
 * option of the difficulty prompt: a Hardcore run with no death since its start is Deathless (rs_unbroken), and
 * still Deathless as its Challenge Mode save is made, it gets the Deathless reward (rs_award).
 *
 * Stats (runstats.bin in the mod's data folder: a record per save clock, as the book of tiers): kept from a
 * new game (or a new Challenge Mode run) to the Mutant Protopet, carried with the save as it saves, back
 * with it as it loads. A save the book has no record for (made before 0.0.84) counts from its load
 * ("part way through" on the screen).
 *   deaths (1.0.5): the game's own count, g_deaths_by_level[level] (hero_record_death: every death the game
 *     respawns him from: health gone as Ratchet, Clank or Giant Clank, the ship's crash, falls below the
 *     level, lava, quicksand, electricity, drowning, the arenas' floors, kill zones), one up in the level he
 *     is on. Not counted: the hoverbike (Barlow 4, Joba 11, his vehicle at hero +0x1830), the Hypnomatic's bot
 *     (hero +0x22B4 4), and void-outs: a slide that never ends (HERO_STATE_SLIP / CLANK_SLIP / the bot's,
 *     0x76 / 0x4E / 0x94, the game kills him after 301 frames of it). Spiderbots, Tankbots, Visibombs and the
 *     Electrolyser / Infiltrator never call it. Each death is written at once under the loaded save's clock
 *     (rs_keep_deaths), so loading that save again keeps it. (To 1.0.4: hero +0x24CC going to 0, which missed
 *     every death that leaves health, as falls, lava and drowning do, and a reload lost those since the save.)
 *   damage taken: that health's drops, and what the health past 80 gave back (overhealth.h).
 *   damage dealt: each hit an enemy reads (Moby_GetHitMessage, +0x2C), before the difficulty divides it;
 *     put down to the weapon read_hit finds (item_of_source) when Ratchet is himself (hero +0x22B4 0, not
 *     space, not Giant Clank): his favourite weapon is the one that dealt most.
 *   wrench swings: the wrench (class 71, its owner +0xB8 the hero) marks each swing that can hit (wrench_update,
 *     L00_0038BF18: pvars +0x7C takes +0x74's count once a swing): each change is a swing.
 *   gadget uses: Circle pressed in play with a gadget in hand (its row +0 not 1, the weapons' kind).
 *   arena rounds: the arena controller (Maktar 2905, Joba 3466) entering state 8, a challenge's fight.
 *   bolts / raritanium: the save's counts going up (collected) or down (spent), a tick at a time.
 *   Platinum / Gold Bolts: as the Items page counts them (save_count_filled_slots, the baseline byte) and
 *     the mod's five Gold Bolts (its count, a Gold weapon bought spends one).
 *   most killed: the Monsterpedia's (g_item_menu_table's names, g_kill_event_counts' kills) this run: its
 *     counts less those at the run's start; its most damage: each row's four biggest sources.
 * The screen: as the Protopet reaches state 21 (yeedil_boss_update: the game's Challenge Mode question waits
 * there for play), its update is held (moby_drive) and the stats show in the mod's message box; X lets it go.
 *
 * Rewards: the first playthrough (cycle 0) finished on a Hardcore save, then its Challenge Mode save made
 * (tiers_clock's case 3): that save's record gets the Hardcore Beaten tag, and Deathless Beaten when no death
 * was counted (still Deathless then). wrench_rewards.txt (for Model Swap Framework): a line per tagged
 * save ("clock gp"), and "card gp" for what the four slots hold now (any save with a tag). */

#define RS_MAX 32
typedef struct {
    uint32_t deaths, taken, dealt, swings, gadgets, rounds, bolts_in, bolts_out, rar_out, flags; /* flags bit 0: part way */
    uint32_t by_item[64];
    uint16_t kills0[64];
    uint8_t src[64][4];
    uint32_t sdmg[64][4];
} rs_t;
static rs_t g_rs;
static uint8_t g_rs_book[RS_MAX][8 + sizeof(rs_t)];
static int g_rs_n = -1, g_rs_played;
static const uint32_t RS_MENU[3] = {0x264630u, 0x2645F0u, 0x2643B0u};  /* g_item_menu_table: 64 x {ids[4], name, value, ...} 24 bytes */
static const uint32_t RS_KILLS[3] = {0x188510u, 0x188510u, 0x188590u}; /* g_kill_event_counts: 64 x {kills, events} */
static const uint32_t RS_DEATHS[3] = {0x13A148u, 0x13A148u, 0x13A1C8u}; /* g_deaths_by_level: s32 per level (hero_record_death) */
#define RS_DISC ((int)(D - DISCS))
#define RS_SHIP 61
#define RS_GIANT 62
#define RS_CLANK 63

static void rs_file(int write) {
    FILE* f = tbook_open("runstats.bin", write ? "wb" : "rb", 0);
    static const char MAGIC[4] = {'S', 'E', 'R', '1'};
    char m[4];
    int k;
    if (!write) g_rs_n = 0;
    if (!f) return;
    if (write) {
        fwrite(MAGIC, 1, 4, f);
        for (k = 0; k < g_rs_n; k++) fwrite(g_rs_book[k], sizeof g_rs_book[k], 1, f);
    } else if (fread(m, 1, 4, f) == 4 && m[0] == 'S' && m[1] == 'E' && m[2] == 'R' && m[3] == '1') {
        while (g_rs_n < RS_MAX && fread(g_rs_book[g_rs_n], sizeof g_rs_book[0], 1, f) == 1) g_rs_n++;
    }
    fclose(f);
}
static void rs_kills_now(uint16_t* out) {
    int i;
    for (i = 0; i < 64; i++) out[i] = rd16(RS_KILLS[RS_DISC] + 4u * (uint32_t)i);
}
static void rs_fresh(int partial) {
    {
        uint8_t* p = (uint8_t*)&g_rs;
        size_t k;
        for (k = 0; k < sizeof g_rs; k++) p[k] = 0;
    }
    g_rs.flags = partial ? 1u : 0u;
    if (partial) rs_kills_now(g_rs.kills0);
}
static int g_rs_base = 0; /* the counts below are this tick's baseline (0: taken afresh next tick) */
static int32_t g_rs_bolts, g_rs_rar, g_rs_hp = -1, g_rs_gdeaths = -1;
static uint8_t g_won, g_card_before, g_card_tags, g_cg_pending;
static int g_card_dirty = 1, g_card_at, g_cg_n;
static int rs_unbroken(void) { return !(g_rs.flags & 1) && g_rs.deaths == 0; }
static void rs_award(void) { /* tiers_clock's case 3, after the last run's record came over */
    if (g_deathless != 1) g_won &= (uint8_t)~2u; /* 0.0.94: Deathless still, as the Challenge Mode save is made */
    if (g_deathless == 3 || g_mode != 2) g_won = 0; /* 0.0.94: Hardcore from part way through, or not Hardcore now */
    if (g_won && cycle() == 1) {
        g_tags |= g_won;
        g_cg_pending = (uint8_t)(g_won & ~g_card_before);
        log_(g_won & 2 ? "Challenge Mode save: Hardcore Beaten and Deathless Beaten tags" : "Challenge Mode save: Hardcore Beaten tag", 0);
    }
    g_won = 0;
}
static void rs_clock(int how, const uint8_t* clock, int zero) {
    int i, k;
    if (g_rs_n < 0) rs_file(0);
    g_rs_base = 0, g_rs_hp = -1, g_rs_gdeaths = -1, g_card_dirty = 1, g_card_at = 120;
    if (how == 0) rs_fresh(0), g_rs_played = 0;
    else if (how == 1) {
        for (i = g_rs_n - 1; i >= 0; i--) {
            for (k = 0; k < 8 && g_rs_book[i][k] == clock[k]; k++) {}
            if (k == 8) break;
        }
        if (i >= 0) copy_bytes(&g_rs, g_rs_book[i] + 8, sizeof g_rs);
        else rs_fresh(1);
        g_won = 0;
    } else if (how == 3) rs_fresh(0), rs_kills_now(g_rs.kills0); /* a new run: the Monsterpedia counts from here */
    else if (how == 4) {
        if (!(g_rs_played && cycle() == 0)) rs_fresh(1); /* a new game's first save keeps what it counted */
        g_won = 0;
    }
    if (zero) return;
    for (i = 0; i < g_rs_n; i++) {
        for (k = 0; k < 8 && g_rs_book[i][k] == clock[k]; k++) {}
        if (k == 8) break;
    }
    if (i == g_rs_n) {
        if (g_rs_n == RS_MAX) { /* full: the oldest goes */
            for (k = 1; k < RS_MAX; k++) copy_bytes(g_rs_book[k - 1], g_rs_book[k], sizeof g_rs_book[0]);
            g_rs_n--;
        }
        i = g_rs_n++;
    }
    copy_bytes(g_rs_book[i], clock, 8);
    copy_bytes(g_rs_book[i] + 8, &g_rs, sizeof g_rs);
    rs_file(1);
}

/* --- counting ------------------------------------------------------------------------------------ */
static int rs_ratchet(void) { return rd8(D->hero + 0x22B4u) == 0 && !space_level() && !giant_clank(); }
static int rs_row(int cls) {
    static int last_cls = -1, last_row = -1;
    int i, j;
    uint32_t t = RS_MENU[RS_DISC];
    if (cls == last_cls) return last_row;
    last_cls = cls, last_row = -1;
    for (i = 0; i < 64 && last_row < 0; i++)
        for (j = 0; j < 4; j++)
            if ((int16_t)rd16(t + 24u * (uint32_t)i + 2u * (uint32_t)j) == cls) { last_row = i; break; }
    return last_row;
}
static void rs_hit(uint32_t moby, uint32_t hit) { /* from get_hit: a hit an enemy reads, before the difficulty */
    static uint32_t seen[16][2];
    static int seen_at[16], seen_next;
    float d = rdf(hit + 0x2C);
    int k, src, row, low = 0;
    uint32_t dmg;
    if (!D || !enemy(moby) || !(d > 0.0f && d < 100000.0f)) return;
    for (k = 0; k < 16; k++)
        if (seen[k][0] == hit && seen[k][1] == moby && g_now - seen_at[k] <= 1) return;
    k = seen_next++ % 16;
    seen[k][0] = hit, seen[k][1] = moby, seen_at[k] = g_now;
    dmg = (uint32_t)(d + 0.5f);
    g_rs.dealt += dmg;
    if (rs_ratchet()) {
        src = item_of_source(rd32(hit + 0x20));
        if (src < 0 || src >= 61) return;
        g_rs.by_item[src] += dmg;
    } else src = space_level() ? RS_SHIP : giant_clank() ? RS_GIANT : RS_CLANK;
    if ((row = rs_row((int16_t)rd16(moby + 0xAA))) < 0) return;
    for (k = 0; k < 4; k++) { /* its four biggest sources (the smallest makes way) */
        if (g_rs.sdmg[row][k] && g_rs.src[row][k] == (uint8_t)src) { g_rs.sdmg[row][k] += dmg; return; }
        if (g_rs.sdmg[row][k] < g_rs.sdmg[row][low]) low = k;
    }
    if (g_rs.sdmg[row][low] <= dmg || g_rs.sdmg[row][low] == 0) g_rs.src[row][low] = (uint8_t)src, g_rs.sdmg[row][low] = dmg;
}
static void rs_absorbed(int n) { if (n > 0) g_rs.taken += (uint32_t)n; } /* the health past 80 gave it back */
static void rs_pad(const uint8_t* report) { /* Circle pressed in play with a gadget in hand */
    static int was;
    int o = !(report[1] & 0x20u), h;
    if (o && !was && D && g_table && g_level >= 0 && (int32_t)rd32(R(D->game_mode)) == 0 && rd8(D->hero + 0x22B4u) == 0 && !g_prompt_on) {
        h = (int32_t)rd32(D->hero + 0x1248u);
        if (h > 0 && h < ITEM_COUNT && h != 10 && rd8(row_of(h)) != 1) g_rs.gadgets++;
    }
    was = o;
}
static uint32_t g_rs_wrench, g_rs_arena;
static int16_t g_rs_swing;
static int g_rs_arena_st = -1, g_rs_look, g_rs_level = -3, g_rs_settle, g_rs_visit;
static void rs_tick(void);

/* --- the screens -------------------------------------------------------------------------------- */
#define RS_LINES 26
static char g_rs_text[RS_LINES][80];
static const char* g_rs_pl[RS_LINES];
static int g_rs_pn, g_rs_slot = -1;
static void rs_num(char* b, int* n, uint32_t v) { /* 1,234,567 */
    char t[16];
    int k = 0, i;
    do t[k++] = (char)('0' + v % 10), v /= 10; while (v);
    for (i = k - 1; i >= 0; i--) {
        b[(*n)++] = t[i];
        if (i && i % 3 == 0) b[(*n)++] = ',';
    }
    b[*n] = 0;
}
static void rs_line(const char* label, const char* text) {
    int n;
    if (g_rs_pn >= RS_LINES) return;
    n = sappend(g_rs_text[g_rs_pn], 0, 80, label);
    n = sappend(g_rs_text[g_rs_pn], n, 80, text);
    g_rs_text[g_rs_pn][n] = 0;
    g_rs_pl[g_rs_pn] = g_rs_text[g_rs_pn];
    g_rs_pn++;
}
static void rs_line_n(const char* label, uint32_t v) {
    char b[24];
    int n = 0;
    rs_num(b, &n, v);
    rs_line(label, b);
}
static void rs_line_of(const char* label, uint32_t v, uint32_t of) {
    char b[32];
    int n = 0;
    rs_num(b, &n, v), b[n++] = '/', rs_num(b, &n, of);
    rs_line(label, b);
}
static void rs_source_name(int src, char* b, int max) {
    uint32_t row;
    const char* own = src == RS_SHIP ? "Ship weapons" : src == RS_GIANT ? "Giant Clank" : src == RS_CLANK ? "Clank" : 0;
    if (own) { b[sappend(b, 0, max, own)] = 0; return; }
    b[0] = 0;
    if (src <= 0 || src >= ITEM_COUNT || !g_table) return;
    if ((g_effective & bit(src)) || tiered(src)) { mod_name(src, b, max); return; } /* "Platinum ...", a tier's */
    row = row_of(src);
    if (!gstr((uint32_t)g_text_original((int32_t)rd32(row + ROW_LABEL)), b, max)) gstr((uint32_t)g_text_original((int16_t)rd16(row + ROW_NAME)), b, max);
}
static void rs_build(void) {
    char b[80];
    int i, k, best = -1, top = -1;
    uint32_t most = 0, kills = 0, bd = 0;
    uint64_t gold_spent = 0;
    g_rs_pn = 0;
    {
        int n = 0;
        char t[48];
        n = sappend(t, n, sizeof t, "Playthrough "), put_int(t, &n, cycle() + 1), n = sappend(t, n, sizeof t, " complete"), t[n] = 0;
        rs_line(t, "");
    }
    if (g_rs.flags & 1) rs_line("(counted from part way through this playthrough)", "");
    rs_line("", "");
    rs_line("Difficulty: ", g_mode != 2 ? "Casual" : g_deathless == 1 ? "Hardcore, Deathless" : "Hardcore");
    rs_line_n("Deaths: ", g_rs.deaths);
    rs_line_n("Damage taken: ", g_rs.taken);
    rs_line_n("Damage dealt: ", g_rs.dealt);
    for (i = 1; i < 61; i++)
        if (g_rs.by_item[i] > most) most = g_rs.by_item[i], best = i;
    if (best > 0) rs_source_name(best, b, sizeof b);
    rs_line("Favorite weapon: ", best > 0 && b[0] ? b : "None");
    rs_line_n("Wrench swings: ", g_rs.swings);
    rs_line_n("Gadget uses: ", g_rs.gadgets);
    rs_line_n("Arena rounds fought: ", g_rs.rounds);
    rs_line_n("Bolts collected: ", g_rs.bolts_in);
    rs_line_n("Bolts spent: ", g_rs.bolts_out);
    {
        int pb = 0;
        for (i = 0; i < 28 * 4; i++) pb += rd8(D->pb_flags + (uint32_t)i) != 0;
        rs_line_of("Platinum Bolts collected: ", (uint32_t)(pb > 40 ? 40 : pb), 40);
        rs_line_of("Gold Bolts collected: ", (uint32_t)gold_count(), GOLD_COUNT);
        rs_line_of("Platinum Bolts spent: ", rd8(D->pb_spent) > 40 ? 40u : rd8(D->pb_spent), 40);
        for (i = 0; i < ITEM_COUNT; i++)
            if (IS_GOLD(i) && (g_platinum & bit(i))) gold_spent++;
        rs_line_of("Gold Bolts spent: ", (uint32_t)gold_spent, GOLD_COUNT);
    }
    rs_line_n("Raritanium spent: ", g_rs.rar_out);
    {
        uint16_t now[64];
        rs_kills_now(now);
        for (i = 0; i < 64; i++) {
            uint32_t d = now[i] >= g_rs.kills0[i] ? (uint32_t)(now[i] - g_rs.kills0[i]) : 0;
            if (d > kills) kills = d, top = i;
        }
    }
    if (top >= 0) {
        int n = gstr((uint32_t)g_text_original((int16_t)rd16(RS_MENU[RS_DISC] + 24u * (uint32_t)top + 8u)), b, 56);
        if (!n) n = sappend(b, 0, sizeof b, "Unknown");
        n = sappend(b, n, sizeof b, " ("), rs_num(b, &n, kills), n = sappend(b, n, sizeof b, ")"), b[n] = 0;
        rs_line("Most killed enemy: ", b);
        for (k = 0, best = -1; k < 4; k++)
            if (g_rs.sdmg[top][k] > bd) bd = g_rs.sdmg[top][k], best = g_rs.src[top][k];
        if (best >= 0) rs_source_name(best, b, sizeof b);
        rs_line("Most damage to them: ", best >= 0 && b[0] ? b : "Unknown");
    } else rs_line("Most killed enemy: ", "None");
    rs_line("", "");
    rs_line("", "");
    rs_line("\x10 Continue", "");
}
static const char* const CONGRATS_HC[] = {
    "Congratulations!", "", "You have beaten Hardcore Mode.", "",
    "While this Challenge Mode save is on your memory", "card, every save on it, new games included, has:",
    "    the Gold wrenches", "    the Gold wrench damage buff (x2)", "",
    "Choose them in Model Swap Framework's Wrench", "Swap menu (Model Swap Framework is needed).", "", "",
    "\x10 Continue"};
static const char* const CONGRATS_DL[] = {
    "Congratulations!", "", "You have beaten Hardcore Mode without dying.", "",
    "While this Challenge Mode save is on your memory", "card, every save on it, new games included, has:",
    "    the Gold and Platinum wrenches", "    the Gold (x2) and Platinum (x4) wrench damage buffs", "",
    "Choose them in Model Swap Framework's Wrench", "Swap menu (Model Swap Framework is needed).", "", "",
    "\x10 Continue"};
static void rs_release(void) {
    if (g_rs_slot >= 0 && g_api->moby_drive) g_api->moby_drive(g_mod, g_rs_slot, 0);
    g_rs_slot = -1;
}
/* endgame_tick's kinds 4 (the stats) and 5 (the congratulations) */
static void rs_prompt(void) {
    if (!g_pick) { prompt_show(); return; }
    prompt_close();
    pause_sound();
    if (g_prompt_kind == 4) rs_release(), log_("playthrough stats closed: the game's Challenge Mode question next", 0);
    else log_("rewards congratulated", 0);
}

/* --- the four slots: which tags the card holds; the file for Model Swap Framework ---------------- */
static uint8_t rs_rec_tags(const uint8_t* r) { return (uint8_t)(r[TSPACE + 10] >> 4 & 3); }
static uint8_t rs_card(void) {
    uint8_t tags = 0;
    int s, k, i;
    size_t n, a;
    tbook_read();
    for (k = 0; k < g_tbook_n && !tags; k++) tags |= rs_rec_tags(g_tbook[k]); /* none tagged: no slot read */
    if (!tags || !g_api->save_read) return 0;
    tags = 0;
    for (s = 0; s < 4; s++) {
        n = g_api->save_read(s, g_hc_save, sizeof g_hc_save); /* 0: an empty slot */
        if (n > sizeof g_hc_save) n = 0;
        for (k = 0; k < g_tbook_n; k++) {
            const uint8_t* c = g_tbook[k];
            uint8_t t = rs_rec_tags(c);
            if (!t || (t & ~tags) == 0) continue;
            for (i = 0; i < 8 && !c[i]; i++) {}
            if (i == 8) continue;
            for (a = 0; a + 8 <= n; a++) {
                for (i = 0; i < 8 && g_hc_save[a + (size_t)i] == c[i]; i++) {}
                if (i == 8) { tags |= t; break; }
            }
        }
    }
    return tags;
}
static void rs_rewards_file(void) {
    static char last[64 * 24 + 16];
    static int last_n = -1;
    char t[sizeof last];
    static const char HEX[] = "0123456789abcdef";
    int n = 0, k, i;
    FILE* f;
    for (k = 0; k < g_tbook_n && n < (int)sizeof t - 32; k++) {
        uint8_t g = rs_rec_tags(g_tbook[k]);
        if (!g) continue;
        for (i = 0; i < 8; i++) t[n++] = HEX[g_tbook[k][i] >> 4], t[n++] = HEX[g_tbook[k][i] & 15];
        t[n++] = ' ', t[n++] = 'y', t[n++] = g & 2 ? 'y' : 'n', t[n++] = '\n';
    }
    n = sappend(t, n, sizeof t, "card ");
    t[n++] = g_card_tags ? 'y' : 'n', t[n++] = g_card_tags & 2 ? 'y' : 'n', t[n++] = '\n';
    if (n == last_n) {
        for (i = 0; i < n && t[i] == last[i]; i++) {}
        if (i == n) return;
    }
    if (!(f = tbook_open("wrench_rewards.txt", "wb", 0))) { log_("cannot write wrench_rewards.txt", 0); return; }
    fwrite(t, 1, (size_t)n, f);
    fclose(f);
    copy_bytes(last, t, (size_t)n), last_n = n;
    log_(g_card_tags & 2 ? "wrench rewards: the card holds a Deathless Beaten save (Gold and Platinum)"
                         : g_card_tags ? "wrench rewards: the card holds a Hardcore Beaten save (Gold)" : "wrench rewards: none on the card", 0);
}

/* --- each tick ------------------------------------------------------------------------------------ */
static uint32_t rs_find(int cls, uint32_t owner) {
    uint32_t m, end = moby_end();
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
        if (live(m) && rd16(m + 0xAA) == cls && (!owner || rd32(m + 0xB8) == owner)) return m;
    return 0;
}
/* 1.0.5: the death into the loaded save's record now (its clock, as rs_clock finds it on a load), so loading
 * that save again brings it back; a save with no record yet gets this run's whole record. */
static void rs_keep_deaths(void) {
    uint8_t clock[8];
    int i, k, zero = 1;
    for (k = 0; k < 8; k++) zero &= (clock[k] = rd8(D->clock + (uint32_t)k)) == 0;
    if (zero) return; /* a new game not saved yet: kept with its first save */
    if (g_rs_n < 0) rs_file(0);
    for (i = g_rs_n - 1; i >= 0; i--) {
        for (k = 0; k < 8 && g_rs_book[i][k] == clock[k]; k++) {}
        if (k == 8) break;
    }
    if (i < 0) { rs_clock(2, clock, 0); return; }
    {
        rs_t r;
        copy_bytes(&r, g_rs_book[i] + 8, sizeof r);
        if (r.deaths >= g_rs.deaths) return;
        r.deaths = g_rs.deaths;
        copy_bytes(g_rs_book[i] + 8, &r, sizeof r);
    }
    rs_file(1);
}
static void rs_death(void) {
    g_rs.deaths++;
    rs_keep_deaths();
    log_("death counted", 0);
    if (g_mode == 2 && g_deathless == 1) {
        g_deathless = 2;
        store_now(); /* kept under this save's clock: a reload doesn't bring the run back */
        log_("Deathless lost: a death on Hardcore", 0);
    }
}
static void rs_tick(void) {
    int mode, hp;
    if (!D) return;
    if (g_card_dirty && --g_card_at <= 0) { /* a save written or loaded: the slots looked at again */
        g_card_dirty = 0;
        g_card_tags = rs_card();
        rs_rewards_file();
    }
    if (g_level < 0) { g_rs_level = g_level; return; }
    mode = (int32_t)rd32(R(D->game_mode));
    if (g_rs_level != g_level) g_rs_level = g_level, g_rs_visit++, g_rs_settle = 30, g_rs_base = 0, g_rs_hp = -1, g_rs_gdeaths = -1, g_rs_wrench = 0, g_rs_arena = 0, g_rs_arena_st = -1;
    if (g_rs_settle > 0) { g_rs_settle--; return; }
    if (mode == 0 && in_ram(hero_moby())) g_rs_played = 1;
    /* bolts and raritanium */
    {
        int32_t b = (int32_t)rd32(R(D->progress)), r = (int32_t)rd32(R(D->progress) + 4u);
        if (g_rs_base) {
            if (b > g_rs_bolts) g_rs.bolts_in += (uint32_t)(b - g_rs_bolts);
            else if (b < g_rs_bolts) g_rs.bolts_out += (uint32_t)(g_rs_bolts - b);
            if (r < g_rs_rar) g_rs.rar_out += (uint32_t)(g_rs_rar - r);
        }
        g_rs_bolts = b, g_rs_rar = r, g_rs_base = 1;
    }
    /* health: damage and deaths */
    hp = (int32_t)rd32(D->hero + 0x24CCu);
    if (hp < -100000 || hp > 100000) hp = g_rs_hp;
    if (g_rs_hp >= 0 && hp < g_rs_hp) g_rs.taken += (uint32_t)(g_rs_hp - (hp > 0 ? hp : 0));
    g_rs_hp = hp;
    if (g_level < 32) { /* the game's death count for this level (see the top) */
        int32_t d = (int32_t)rd32(RS_DEATHS[RS_DISC] + 4u * (uint32_t)g_level);
        if (d < 0 || d > 1000000) d = g_rs_gdeaths;
        if (g_rs_gdeaths >= 0 && d == g_rs_gdeaths + 1) {
            int st = (int32_t)rd32(D->hero + 0x2294u), who = rd8(D->hero + 0x22B4u);
            uint32_t v = rd32(D->hero + 0x1830u);
            if (st == 0x76 || st == 0x4E || st == 0x94) log_("death not counted: a void-out (stuck sliding)", 0);
            else if (who == 4) log_("death not counted: the Hypnomatic's bot", 0);
            else if ((g_level == 4 || g_level == 11) && live(v)) log_("death not counted: the hoverbike", 0);
            else rs_death();
        }
        g_rs_gdeaths = d;
    }
    /* the wrench's swings */
    if (!g_rs_wrench || !live(g_rs_wrench) || rd16(g_rs_wrench + 0xAA) != 71 || rd32(g_rs_wrench + 0xB8) != hero_moby()) {
        g_rs_wrench = 0;
        if (--g_rs_look <= 0 && in_ram(hero_moby())) {
            g_rs_look = 30;
            if ((g_rs_wrench = rs_find(71, hero_moby())) != 0 && in_ram(rd32(g_rs_wrench + 0x68))) g_rs_swing = (int16_t)rd16(rd32(g_rs_wrench + 0x68) + 0x7C);
            else g_rs_wrench = 0;
        }
    } else {
        uint32_t v = rd32(g_rs_wrench + 0x68);
        if (in_ram(v)) {
            int16_t s = (int16_t)rd16(v + 0x7C);
            if (s != g_rs_swing) g_rs_swing = s, g_rs.swings++;
        }
    }
    /* arena challenges */
    if (g_level == 2 || g_level == 11) {
        int cls = g_level == 2 ? 2905 : 3466;
        if (!g_rs_arena || !live(g_rs_arena) || rd16(g_rs_arena + 0xAA) != cls) g_rs_arena = rs_find(cls, 0), g_rs_arena_st = -1;
        if (g_rs_arena) {
            int st = rd8(g_rs_arena + 0x20);
            if (st == 8 && g_rs_arena_st >= 0 && g_rs_arena_st != 8) {
                g_rs.rounds++;
                oh_refill(); /* 1.0.5 (RatchetTaun): the game fills his health for a new challenge; his health past 80 too */
            }
            g_rs_arena_st = st;
        }
    }
    /* the Mutant Protopet beaten: its update held at state 21 while the stats show */
    if (g_level == 20 && g_rs_slot < 0 && !(g_prompt_on && g_prompt_kind == 4)) {
        static int shown_visit = -1;
        uint32_t boss;
        if (shown_visit != g_rs_visit && (boss = rs_find(4576, 0)) != 0 && rd8(boss + 0x20) == 21) {
            shown_visit = g_rs_visit;
            g_won = cycle() == 0 && g_mode == 2 && g_deathless != 3 ? (uint8_t)(1 | (g_deathless == 1 ? 2 : 0)) : 0; /* 0.0.94: 3, Hardcore from part way: none */
            g_card_before = rs_card();
            se_event(SE_EVENT_RUN_BEATEN, g_won, 0); /* 1.1.1 (api.h) */
            if (!SE_UP(SED_RUN_STATS)) { /* 1.1.1: another mod shows its own: the rewards as ever, no screen */
                log_("Protopet beaten: the playthrough stats left to another mod", 0);
                return;
            }
            if (g_api->moby_drive && g_api->moby_slot_of) {
                int slot = g_api->moby_slot_of(boss);
                if (slot >= 0 && g_api->moby_drive(g_mod, slot, 1) == OPENRAC_HOOK_OK) g_rs_slot = slot;
            }
            if (g_rs_slot < 0) log_("playthrough stats: the Protopet's update could not be held (the game's question may come first)", 0);
            rs_build();
            if (g_prompt_on) prompt_close();
            g_pl = g_rs_pl, g_pn = g_rs_pn, g_prompt_kind = 4;
            g_prompt_on = 1, g_pick = 0, g_prompt_w = 0, g_prompt_at = g_now;
            pause_sound();
            log_(g_won & 2 ? "Protopet beaten: playthrough stats shown (Hardcore, Deathless, first playthrough)"
                           : g_won ? "Protopet beaten: playthrough stats shown (Hardcore, first playthrough)" : "Protopet beaten: playthrough stats shown", 0);
        }
    } else if (g_level != 20) {
        if (g_rs_slot >= 0) g_rs_slot = -1; /* a drive ends with its level */
    }
    /* the congratulations, once play is back after the Challenge Mode save */
    if (g_cg_pending && !g_prompt_on && mode == 0 && in_ram(hero_moby()) && ++g_cg_n >= 180) {
        int dl = g_cg_pending & 2;
        g_cg_pending = 0, g_cg_n = 0;
        g_pl = dl ? CONGRATS_DL : CONGRATS_HC;
        g_pn = dl ? (int)(sizeof CONGRATS_DL / sizeof CONGRATS_DL[0]) : (int)(sizeof CONGRATS_HC / sizeof CONGRATS_HC[0]);
        g_prompt_kind = 5, g_prompt_on = 1, g_pick = 0, g_prompt_w = 0, g_prompt_at = g_now;
        pause_sound();
        log_(dl ? "rewards: Deathless Beaten congratulated" : "rewards: Hardcore Beaten congratulated", 0);
    }
}

/* --- the pause menu's Specials page (1.0.5; OpenRAC's 1.43 interface: ui_specials_item, OPENRAC_UI_LIST) ----
 * 1.0.14 (the user): "Endgame" (the Mods list's font drops the apostrophe of "Slim's": the small font's ' is its
 * comma raised 7, cut by the list's rows) opens a page of two: the Death Tracker (the deaths of the game in play
 * and of each save on the memory card, as their records keep them, with the save's mode) and the Platinum and Gold
 * weapons' descriptions (the manifest's, as the launcher's settings show them). Read as each page opens. */
static int g_rs_page = -1, g_rs_root = -1;
static char g_rs_val[5][40];
static const char* g_rs_choice[5];
static openrac_ui_item g_rs_items[5];
static const char* const RS_MODE[3] = {"", "  Casual", "  Hardcore"};
static void rs_deaths_text(char* b, uint32_t deaths, int mode) {
    int n = 0;
    put_int_(b, 40, &n, (int)deaths);
    n = sappend(b, n, 40, deaths == 1 ? " death" : " deaths");
    n = sappend(b, n, 40, RS_MODE[mode >= 0 && mode <= 2 ? mode : 0]);
    b[n] = 0;
}
static int rs_mode_of(const uint8_t* clock) { /* a save's mode from the book of tiers, by its clock: 0 not known */
    int i, k;
    for (i = 0; i < g_tbook_n; i++) {
        for (k = 0; k < 8 && g_tbook[i][k] == clock[k]; k++) {}
        if (k == 8) return (g_tbook[i][TREC - 1] & 3) <= 2 ? g_tbook[i][TREC - 1] & 3 : 0;
    }
    return 0;
}
static void rs_page_fill(void) {
    static const char* const LABEL[5] = {"This game", "Save 1", "Save 2", "Save 3", "Save 4"};
    openrac_ui_content c;
    int s, k, i;
    if (g_rs_n < 0) rs_file(0);
    rs_deaths_text(g_rs_val[0], g_rs.deaths, g_mode);
    for (s = 0; s < 4; s++) {
        size_t n = g_api->save_read ? g_api->save_read(s, g_hc_save, sizeof g_hc_save) : 0, a;
        int found = -1;
        if (n > sizeof g_hc_save) n = 0;
        for (k = 0; k < g_rs_n && n; k++) {
            const uint8_t* c8 = g_rs_book[k];
            for (i = 0; i < 8 && !c8[i]; i++) {}
            if (i == 8) continue;
            for (a = 0; a + 8 <= n; a++) {
                for (i = 0; i < 8 && g_hc_save[a + (size_t)i] == c8[i]; i++) {}
                if (i == 8) { found = k; break; }
            }
        }
        if (!n) copy_bytes(g_rs_val[s + 1], "Empty", 6);
        else if (found < 0) copy_bytes(g_rs_val[s + 1], "Not counted", 12);
        else {
            rs_t r;
            copy_bytes(&r, g_rs_book[found] + 8, sizeof r);
            rs_deaths_text(g_rs_val[s + 1], r.deaths, rs_mode_of(g_rs_book[found]));
        }
    }
    for (k = 0; k < 5; k++) {
        g_rs_choice[k] = g_rs_val[k];
        g_rs_items[k].kind = OPENRAC_UI_CHOICE, g_rs_items[k].flags = 0, g_rs_items[k].label = LABEL[k];
        g_rs_items[k].choices = &g_rs_choice[k], g_rs_items[k].choice_count = 1, g_rs_items[k].choice = 0;
    }
    c.size = sizeof c, c.title = "Death Tracker", c.items = g_rs_items, c.item_count = 5, c.footer = 0, c.footer_count = 0;
    g_api->ui_set(g_mod, g_rs_page, &c);
}
static void rs_page_fn(void* user, int page, const openrac_ui_event* e) {
    (void)user, (void)page;
    if (e && e->kind == OPENRAC_UI_SHOW) rs_page_fill();
}
/* The weapons' descriptions: each name, then its description in lines of at most RS_WRAP characters. */
static const char* const RS_WD[21][2] = {
    {"Platinum Heavy Lancer", "Knockback on first and every fifth hit on a target."},
    {"Platinum Mini-Nuke", "4 seconds of DOT AOE"},
    {"Platinum Multi-Star", "Move while firing and blades fly longer and hit more times."},
    {"Platinum HK22 Gun", "Intelligent non-wasteful targeting and small AOE."},
    {"Platinum Vaporizer", "3 shot burst fire and increased range."},
    {"Platinum Megaturret Glove", "Doubled rate of fire. tripled missile velocity, kills with a turret refresh that turret to full lifespan / ammo for free."},
    {"Platinum Blitz Cannon", "Kills stack fire rate and have a chance to return ammo."},
    {"Platinum Kilonoid", "Consecutive hits on the same target without switching targets stack fire rate and damage."},
    {"Platinum Meteor Gun", "Straight firing, quadrupled velocity and range."},
    {"Platinum Heavy Bouncer", "Bomblets are less fragile and wasteful and if they don't find a target or explode by their normal expiry they launch at high speed towards the nearest enemy."},
    {"Platinum Megarocket Cannon", "Massively improved AOE."},
    {"Platinum Plasma Storm", "At the end of a plasma orb's life it fires tendrils once more at all enemies in range regardless of if it's hit them before."},
    {"Platinum Tetrabomb Gun", "Mines fly twice as fast (This has more utility than you might think and this weapon does NOT need more of a buff."},
    {"Platinum Tankbot Glove", "Doubled lifespan and touching enemies no longer self-destructs."},
    {"Platinum Black Sheepinator", "50% range increase."},
    {"Platinum Tesla Barrier", "Stores a portion of all damage absorbed and dealt by the shield in a pool that releases violently when the it breaks."},
    {"Gold Visibomb", "AOE increase and enemies that take Visibomb damage take increased damage from all sources for a short time."},
    {"Gold Tesla Claw", "More efficient damage speed and multiplied chaining."},
    {"Gold Decoy Glove", "Health increase based on the amount of aggro'd enemies and actually decent explosive damage on expiry."},
    {"Gold Bomb Glove", "Kills throw a second bomb at the nearest enemy."},
    {"Gold Walloper", "Each kill gives 10% more damage, a 10% faster punch and 10% more reach for 30 s, stacking."},
};
/* 1.0.18 (the user): two pages, Platinum Weapons (RS_WD 0-15) and Gold Weapons (16-20), and the descriptions wrapped by
 * the font's widths (font_glyphs(): each glyph's advance, byte 3) to the row's room instead of 34 characters: the room is
 * 1.45 times the width of "Knockback on first and every", which the user's screenshot shows filling 1120 of the box's
 * 1730 pixels after the indent (two spaces, was three). Without the glyph table each character counts 11. */
#define RS_WRAP 63
#define RS_WLINES 120
static char g_rs_wtext[RS_WLINES][RS_WRAP + 1];
static openrac_ui_item g_rs_witems[RS_WLINES];
static int g_rs_ppage = -1, g_rs_gpage = -1;
static float rs_glyph(uint32_t glyphs, char c) { return glyphs ? (float)rd8(glyphs + (uint32_t)(uint8_t)c * 4u + 3u) : 11.0f; }
static void rs_wpage_fill(int page) {
    const int gold = page == g_rs_gpage, first = gold ? 16 : 0, last = gold ? 21 : 16;
    const uint32_t glyphs = font_glyphs();
    const char* ref = "Knockback on first and every";
    openrac_ui_content c;
    float room = 0.0f;
    int w, n = 0;
    while (*ref) room += rs_glyph(glyphs, *ref++);
    room *= 1.45f;
    for (w = first; w < last && n < RS_WLINES - 2; w++) {
        const char* t = RS_WD[w][1];
        if (w > first) g_rs_wtext[n][0] = 0, n++; /* a blank row between weapons */
        sappend(g_rs_wtext[n], 0, RS_WRAP + 1, RS_WD[w][0]), n++;
        while (*t && n < RS_WLINES) { /* the description, indented, cut at a space */
            int len = 0, cut = 0;
            float px = 0.0f;
            while (t[len] && len < RS_WRAP - 2 && (px += rs_glyph(glyphs, t[len])) <= room) { if (t[len] == ' ') cut = len; len++; }
            if (t[len] && cut) len = cut;
            copy_bytes(g_rs_wtext[n], "  ", 2), copy_bytes(g_rs_wtext[n] + 2, t, (size_t)len), g_rs_wtext[n][2 + len] = 0;
            t += len;
            while (*t == ' ') t++;
            n++;
        }
    }
    for (w = 0; w < n; w++) {
        /* 1.0.15: buttons, not text rows: a list's cursor rests only on items that take it (settle_cursor), so a list
         * of text rows never moved (Up/Down row by row, Left/Right a screen; a list activates nothing) */
        g_rs_witems[w].kind = OPENRAC_UI_BUTTON, g_rs_witems[w].flags = 0, g_rs_witems[w].label = g_rs_wtext[w];
        g_rs_witems[w].choices = 0, g_rs_witems[w].choice_count = 0, g_rs_witems[w].choice = 0;
    }
    c.size = sizeof c, c.title = gold ? "Gold Weapons" : "Platinum Weapons", c.items = g_rs_witems, c.item_count = (uint32_t)n, c.footer = 0, c.footer_count = 0;
    g_api->ui_set(g_mod, page, &c);
}
static void rs_wpage_fn(void* user, int page, const openrac_ui_event* e) {
    (void)user;
    if (e && e->kind == OPENRAC_UI_SHOW) rs_wpage_fill(page);
}
static void rs_root_fn(void* user, int page, const openrac_ui_event* e) {
    static const char* const LABEL[3] = {"Death Tracker", "Platinum Weapons", "Gold Weapons"};
    static openrac_ui_item items[3];
    openrac_ui_content c;
    int k;
    (void)user, (void)page;
    if (!e) return;
    if (e->kind == OPENRAC_UI_SHOW) {
        for (k = 0; k < 3; k++)
            items[k].kind = OPENRAC_UI_BUTTON, items[k].flags = 0, items[k].label = LABEL[k], items[k].choices = 0, items[k].choice_count = 0, items[k].choice = 0;
        c.size = sizeof c, c.title = "Endgame", c.items = items, c.item_count = 3, c.footer = 0, c.footer_count = 0;
        g_api->ui_set(g_mod, g_rs_root, &c);
    } else if (e->kind == OPENRAC_UI_CHOOSE && g_api->ui_open) {
        const int to = e->item == 0 ? g_rs_page : e->item == 1 ? g_rs_ppage : e->item == 2 ? g_rs_gpage : -1;
        if (to >= 0) g_api->ui_open(g_mod, to);
    }
}
static void rs_page_make(const openrac_api* api) { /* from openrac_mod_load */
    typedef int (*specials_fn)(openrac_mod*, const char*, int);
    specials_fn add = (specials_fn)entry(api, (uint32_t)offsetof(openrac_api, ui_specials_item), 43);
    if (!add || !api->ui_page || !api->ui_set) return; /* an OpenRAC before 1.43: no page */
    g_rs_root = api->ui_page(g_mod, 0, rs_root_fn, 0);
    g_rs_page = api->ui_page(g_mod, OPENRAC_UI_LIST, rs_page_fn, 0);
    g_rs_ppage = api->ui_page(g_mod, OPENRAC_UI_LIST, rs_wpage_fn, 0);
    g_rs_gpage = api->ui_page(g_mod, OPENRAC_UI_LIST, rs_wpage_fn, 0);
    if (g_rs_root < 0 || add(g_mod, "Endgame", g_rs_root) != OPENRAC_HOOK_OK) {
        g_rs_root = g_rs_page = g_rs_ppage = g_rs_gpage = -1;
        log_("the Specials page could not be added", 0);
    }
}
