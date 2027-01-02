/* Slim's Endgame: difficulty and experience (included by slims_endgame.c after tiers.h).
 *
 * Difficulty (NG++'s method, the user's tables, every run). Run n = the game's Challenge Mode count
 * (cycle(): 0 the first playthrough). Casual (and a save that hasn't chosen yet) and Hardcore each
 * have a table: enemy health, enemy damage, bosses' extra health, from the first run to CM6; past CM6
 * each adds its step a run up to its most. Every hit the game posts on a moby but Ratchet (and his own
 * vehicle) has its damage divided by health x (boss ? bosses' extra : 1) for the call (Moby_PostHit),
 * then given back, as NG++'s post_hit_with does; the mod's own extra hits too. On top of the game's own
 * health for that run. Ratchet's damage from an enemy's hit (Hero_TakeDamage, a hit another moby
 * sent) is multiplied by enemy damage, the fraction carried to the next hit; falls and lava aren't.
 * Bosses (as the user listed them): Oozla's Swamp Monster I (arms, eye) and II, Maktar's Chainblade
 * and B2 Brawler, Endako's Thug helicopter, Siberius' Thief, Joba's Arachnoid and Megapede, Yeedil's
 * Mutant Protopet; not Snivelak's mech (no division of any kind: mech_part, 1.0.26), not the Giant Clank fights.
 *
 * Experience (Moby_RecordDeath: the game's SetDeathBits adds a kill's XP to the killing weapon's count,
 * g_weaponXp, and Ratchet's, g_player_stats +0xC; the mod takes both before and after and reshapes
 * what was added). First the fixes, each a setting, then Hardcore's cut:
 *   Grelbin's Protopets (class 2921 on Grelbin, 338 XP each there) give Damosel's (202): x202/338.
 *   Lancer, Gravity Bomb, Blitz Gun x0.5, Pulse Rifle, Lava Gun x0.7, toward the game's own versions.
 *   First kill (per save) of Chainblade, the B2 Brawler: 1.5 x Swamp Monster I's XP; the Arachnoid,
 *   the Megapede: 2 x. Swamp Monster I = its 800, x12 in Challenge Mode (the game's Oozla factor).
 *   Barlow: x0.85.
 *   Hardcore: health XP x0.6 (x0.3 once Ratchet's max health is 40 or more), weapon XP x0.6 (x0.8 toward
 *   a Hyper tier).
 * Snivelak's mech (class 3961) never goes through SetDeathBits (its own health, 600, in its vars):
 * as it goes down (its state 17) the weapon in hand and Ratchet get 4 x Swamp Monster I's XP, then
 * Barlow's / Hardcore's rules as any kill. The Spiderbot Glove, Synthenoid and Clank Zapper need half
 * the XP for the game's own versions (their rows' goal, +0x6C, halved while below the last). */

static const struct { int8_t level; int16_t cls; } BOSS_OF[] = {
    {1, 2701}, {1, 2702}, {1, 2644},  /* Oozla: Swamp Monster I's arms and eye, Swamp Monster II */
    {2, 2552}, {2, 2628}, {2, 2635},  /* Maktar arena: Chainblade, the B2 Brawler's legs and head */
    {3, 3210},                        /* Endako: the Thug helicopter (endako_boss_update) */
    {7, 3679},                        /* Siberius: the Thief */
    {11, 2874}, {11, 3402},           /* Joba arena: Arachnoid, Megapede */
    {20, 4576},                       /* Yeedil: the Mutant Protopet */
};
static int is_boss(uint32_t m) {
    int k, c = rd16(m + 0xAA);
    for (k = 0; k < (int)(sizeof BOSS_OF / sizeof BOSS_OF[0]); k++)
        if (BOSS_OF[k].cls == c && BOSS_OF[k].level == g_level) return 1;
    return 0;
}

/* The user's tables: first playthrough, CM1 ... CM6, then a step a run up to the most. */
typedef struct { float run[7], step, most; } curve;
static const curve CURVES[2][3] = {
    {{{1, 1, 4, 6, 9, 11, 13}, 2.0f, 100.0f},                       /* Casual: enemy health */
     {{1, 1, 1.5f, 1.75f, 2, 2.25f, 2.5f}, 0.25f, 5.0f},            /*         enemy damage */
     {{2, 1.5f, 2.5f, 3, 3.5f, 3.75f, 4}, 0.25f, 100.0f}},          /*         bosses' extra health */
    {{{1.5f, 1.5f, 5, 7, 10, 12, 15}, 2.0f, 100.0f},                /* Hardcore */
     {{1.25f, 1.25f, 1.75f, 2, 2.25f, 2.5f, 3}, 0.25f, 10.0f},
     {{2.5f, 2, 3, 3.5f, 4, 4.5f, 5}, 0.5f, 100.0f}},
};
static float figure_of(int hardcore, int which) {
    const curve* c = &CURVES[hardcore][which];
    int n = cycle();
    float v;
    if (g_dhold && g_dhold == n + 1) return 1.0f; /* 0.0.60: held for this run (the hold prompt): the game's own */
    if (n <= 6) return c->run[n];
    v = c->run[6] + c->step * (float)(n - 6);
    return v > c->most ? c->most : v;
}
static float figure(int which) { return figure_of(g_mode == 2, which); }
/* Chainblade and the B2 Brawler keep Casual's figures in Hardcore too (the user, 13 Dec) */
static int maktar_boss(uint32_t m) {
    int c = rd16(m + 0xAA);
    return g_level == 2 && (c == 2552 || c == 2628 || c == 2635);
}
/* 0.0.72 (the user, 19 Dec): no difficulty change of any kind in the two Giant Clank sections (Dobbo
 * Orbit 22, Damosel Orbit 23): hits, Ratchet's damage and Hardcore's XP as the game has them */
static int giant_clank(void) { return g_level == 22 || g_level == 23; }
/* 1.0.5 (the user, 29 Dec): no damage change either way while he plays as Clank (hero +0x22B4 1, HERO_AS_CLANK): enemies' hits on him and his (and his Gadgetbots') hits on them are
 * the game's own; read hit by hit, so it is back the moment he is Ratchet again */
static int clank_section(void) { return D && rd8(D->hero + 0x22B4u) == 1; } /* HERO_AS_CLANK (4: the Hypnomatic's bot) */
/* The space combat levels: Feltzin, Hrugis, Gorn, Wupash */
static int space_level(void) { return g_level == 5 || g_level == 10 || g_level == 15 || g_level == 25; }
/* His side in space: his ship (4031), its parts (equipment_spawn_part_moby's 4305-4325, 4742-4744),
 * the hub's hull (3412) and Hrugis's freighters (3262) (NG++ space_missions.cpp). 0.0.72 (the user, 19
 * Dec: space combat never raises enemies' damage past the game's Challenge Mode): their hits taken are
 * never divided either, so what enemies do to them is the game's own. */
static int player_side(uint32_t m) {
    int c = in_ram(m) ? (int16_t)rd16(m + 0xAA) : -1;
    return c == 4031 || c == 3412 || c == 3262 || (c >= 4305 && c <= 4325) || (c >= 4742 && c <= 4744);
}
/* 1.0.29 (the user, 1 Jan): Grelbin's and Yeedil's enemies' health rises 10% faster a run than the rest's: this run's
 * rise over the first playthrough's figure x1.1, to the same most. Bosses (the Protopet), XP and the wrench as before. */
static float enemy_health(int hc, uint32_t victim) {
    const curve* c = &CURVES[hc][0];
    float f = figure_of(hc, 0);
    if ((g_level == 19 || g_level == 20) && !is_boss(victim) && f > c->run[0])
        if ((f = c->run[0] + (f - c->run[0]) * 1.1f) > c->most) f = c->most;
    return f;
}
static float hit_divisor(uint32_t victim) {
    int hc = g_mode == 2 && !maktar_boss(victim);
    if (giant_clank() || clank_section()) return 1.0f;
    if (space_level() && (player_side(victim) || g_power_core)) return 1.0f; /* 0.0.73: the Power Core: the game's own (space.h) */
    if (g_level == 25 && g_mode == 2 && cycle() == 0) return 1.0f; /* 0.0.72: Hardcore's first playthrough: Wupash as the game has it */
    /* 0.0.46: an enemy fed by crystals takes 20% less again for each (crystals.h) */
    /* 1.1.1: each part left out while another mod has stood it down (api.h) */
    return (SE_UP(SED_ENEMY_HEALTH) ? enemy_health(hc, victim) : 1.0f) * (is_boss(victim) && SE_UP(SED_BOSS_HEALTH) ? figure_of(hc, 2) : 1.0f) /
           crystal_taken(victim);
}

/* 1.0.26 (a tester: a whole clip of a Seraph RYNO II barely marked the mech, Casual CM3; the user: its health is never
 * to be touched): the mech (class 3961) and its arms (class 2024) are MOBY_TYPE_CREATURE in Snivelak's class data
 * (LEVEL16.WAD core, class +0x46 = 5), so enemy() took them for enemies and every hit they read was divided by enemy
 * health (Casual CM3 /6). UpdateSnivelakBossDamage reads its hit on the mech, then its body, then either arm (pvars
 * +0x1F0, +0x238, +0x23C): none of the four is touched now, as the game has them. */
static uint32_t g_mp_mech;
static int g_mp_level = -2, g_mp_looked = -1;
static int mech_part(uint32_t m) {
    uint32_t pv, x, end;
    if (g_level != 16 || !in_ram(m)) return 0;
    if (rd16(m + 0xAA) == 3961) return 1;
    if (g_mp_level != g_level) g_mp_level = g_level, g_mp_mech = 0, g_mp_looked = -1;
    if (!g_mp_mech || !in_ram(g_mp_mech) || rd16(g_mp_mech + 0xAA) != 3961) {
        if (g_mp_looked == g_now) return 0; /* looked for this tick */
        g_mp_looked = g_now, g_mp_mech = 0, end = moby_end();
        for (x = moby_base(); in_ram(x) && x + 0x100u <= end; x += 0x100u)
            if (rd16(x + 0xAA) == 3961 && rd8(x + 0x20) < 0x80) { g_mp_mech = x; break; }
        if (!g_mp_mech) return 0;
    }
    pv = rd32(g_mp_mech + 0x68u);
    return in_ram(pv) && (m == rd32(pv + 0x1F0u) || m == rd32(pv + 0x238u) || m == rd32(pv + 0x23Cu));
}

/* Moby_PostHit's original (the division is at the read, hit_divide: not every hit comes this way) */
static void post_scaled(uint32_t victim, uint32_t request) { g_post_original(victim, request); }

/* The difficulty's division, as a moby reads its hit (Moby_GetHitMessage, +0x2C what its damage path
 * takes off its health). The Lancer's shots, among others, put their hits in the queue without
 * Moby_PostHit (the 0.0.9 log: every Lancer hit read, none posted), so it is done here, once per hit:
 * the queue's entries (0x40 bytes, 64) remembered with the damage the mod left in them. */
static uint32_t g_div_at[64];
static float g_div_left[64];
static float space_scale(uint32_t victim, uint32_t hit); /* 0.0.73: a Mega space weapon's hit (space.h) */
static int g_arena_hit[2] = {-100000, -100000}; /* 0.0.74: Chainblade's, the B2 Brawler's last hit read */
static void hit_divide(uint32_t moby, uint32_t hit) {
    int k = (int)((hit >> 6) & 63u);
    float d = rdf(hit + 0x2C), div, mult;
    if (!D || moby == hero_moby() || moby == rd32(D->hero + 0x1830u) || !(d > 0.0f && d < 100000.0f)) return;
    if (mech_part(moby)) return; /* 1.0.26: Snivelak's mech, as the game has it */
    if (g_level == 2 && in_ram(moby)) { /* the arena bosses: a hit read (their first defeat's proof, arena_tick) */
        int c = (int16_t)rd16(moby + 0xAA);
        if (c == 2552) g_arena_hit[0] = g_now;
        else if (c == 2628 || c == 2635) g_arena_hit[1] = g_now;
    }
    if (g_div_at[k] == hit && g_div_left[k] == d) return; /* this hit, read again */
    mult = space_scale(moby, hit);
    /* 1.0.6 (the user): from Challenge Mode 3 the wrench (class 71: every version, Model Swap Framework's Gold
     * and Platinum ones included, its swing and its throw) hits that much harder as enemies' health has grown
     * since CM2 (this run's figure over CM2's: Casual CM3 x1.5, CM4 x2.25; Hardcore CM3 x1.4, CM4 x2), so each
     * wrench keeps its step over the last and none falls behind */
    if (cycle() >= 3 && !giant_clank() && !clank_section() && SE_UP(SED_WRENCH_CATCHUP) && (enemy(moby) || is_boss(moby) || maktar_boss(moby))) {
        uint32_t src = rd32(hit + 0x20);
        if (in_ram(src) && rd16(src + 0xAA) == 71) {
            int hc = g_mode == 2 && !maktar_boss(moby);
            float cm2 = CURVES[hc][0].run[2], now = figure_of(hc, 0);
            if (cm2 > 0.0f && now > cm2) mult *= now / cm2;
        }
    }
    /* 1.0.1 (testers: Tabora's and Grelbin's crystals took 5-6 RYNO hits in CM3 Hardcore; the user: never meant):
     * the difficulty's division is for enemies and bosses only, not crystals, crates or other breakables */
    div = enemy(moby) || is_boss(moby) || maktar_boss(moby) || space_level() ? hit_divisor(moby) : 1.0f;
    if ((enemy(moby) || is_boss(moby) || maktar_boss(moby) || space_level()) && se_filtered(SE_FILTER_ENEMY_HEALTH)) {
        div = (float)se_filter(SE_FILTER_ENEMY_HEALTH, moby, 0, div); /* 1.1.1: other mods' filters (api.h) */
        if (!(div > 0.0f)) div = 1.0f;
    }
    if (div == 1.0f && mult == 1.0f) return;
    wrf(hit + 0x2C, d * mult / div);
    g_div_at[k] = hit, g_div_left[k] = rdf(hit + 0x2C);
}

/* --- Ratchet's damage from enemies ---------------------------------------------------------------- */
static float g_damage_carry;
static void take_damage(int32_t amount) {
    float d, x;
    int32_t whole;
    /* 0.0.46: a crystal-fed enemy's hit 20% more for each crystal (crystals.h) */
    /* 0.0.72: never in the Giant Clank sections or space combat (the user, 19 Dec) */
    if (amount <= 0 || g_enemy_hit != g_now || giant_clank() || clank_section() || space_level()) {
        g_damage_original(amount);
        return;
    }
    d = (SE_UP(SED_ENEMY_DAMAGE) ? figure(1) : 1.0f) * crystal_dealt(g_enemy_hit_by); /* 1.1.1: stood down (api.h) */
    if (se_filtered(SE_FILTER_ENEMY_DAMAGE)) d = (float)se_filter(SE_FILTER_ENEMY_DAMAGE, g_enemy_hit_by, amount, d);
    if (d == 1.0f || !(d >= 0.0f)) {
        g_damage_original(amount);
        return;
    }
    x = (float)amount * d + g_damage_carry;
    whole = (int32_t)x;
    g_damage_carry = x - (float)whole;
    g_damage_original(whole);
}

/* --- experience ----------------------------------------------------------------------------------- */
#define SM1_XP 800    /* Swamp Monster I's arms and eye (Oozla's moby data, its +0xB6) */
#define OOZLA_CM 12   /* the game's Challenge Mode factor for Oozla (moby_scale_by_difficulty) */
static int64_t sm1_xp(void) { return cycle() >= 1 ? SM1_XP * OOZLA_CM : SM1_XP; }
static int32_t g_xp_was[ITEM_COUNT], g_hxp_was;
static uint32_t health_xp_at(void) { return R(D->progress) + 0x14u; } /* g_player_stats.earned */
static int last_version(int item) { return (int16_t)rd16(row_of(item) + 0x4A) == 0; }
/* the arena bosses whose first kill pays (a bit of g_arena_first, kept in the book beside the mode) */
static int arena_bit(int cls) {
    if (g_level == 2) return cls == 2552 ? 1 : cls == 2628 || cls == 2635 ? 2 : 0;
    if (g_level == 11) return cls == 2874 ? 4 : cls == 3402 ? 8 : 0;
    return 0;
}
static int64_t share(int64_t x, int num, int den) { return x * num / den; }
/* what a kill (or the mech's award) added, reshaped; cls -1 for the mech's award */
static void xp_shape(int cls, int64_t* h, int64_t* w, int item) {
    int i, b;
    int64_t sum = 0;
    if (cls >= 0 && g_xp_grelbin && g_level == 19 && cls == 2921) {
        *h = share(*h, 202, 338);
        for (i = 0; i < ITEM_COUNT; i++) w[i] = share(w[i], 202, 338);
    }
    if (cls >= 0 && g_xp_arena && (b = arena_bit(cls)) && !(g_arena_first & b)) {
        int64_t target = sm1_xp() * (g_level == 2 ? 3 : 4) / 2;
        for (i = 0; i < ITEM_COUNT; i++) sum += w[i] > 0 ? w[i] : 0;
        if (*h > 0 || sum > 0) {
            g_arena_first |= (uint8_t)b;
            *h = target;
            if (sum > 0) for (i = 0; i < ITEM_COUNT; i++) w[i] = w[i] > 0 ? w[i] * target / sum : w[i];
            else if (item > 0 && item < ITEM_COUNT && tw_of(item) >= 0) w[item] = target;
            log_("first kill of an arena boss: its XP raised", 0);
        }
    }
    for (i = 0; i < ITEM_COUNT; i++) {
        int pct = 100;
        if (w[i] <= 0) continue;
        /* 0.0.74 (the user, 20 Dec): the slow five 35% less than standard below Hyper (V1 to Ultra), and
         * Hardcore's cut added to it, not multiplied: Casual 65%, Hardcore 100 - 35 - 40 = 25% */
        if (g_xp_slow && !last_version(i) && (i == 30 || i == 42 || i == 26 || i == 23 || i == 29)) pct -= 35;
        /* 1.0.3 (the user: XP far slower at Platinum Mega than at Hyper): a Platinum (or Gold) weapon takes Hardcore's
         * tier cut, 20%, at every version; other weapons 40% below their tiers, as before */
        if (g_mode == 2 && !giant_clank() && SE_UP(SED_XP_HARDCORE)) pct -= (tiered(i) && last_version(i) && xp_step(g_tier[i])) || (g_platinum & bit(i)) ? 20 : 40;
        if (g_xp_barlow && g_level == 4) w[i] = share(w[i], 85, 100);
        w[i] = share(w[i], pct, 100);
        /* 1.0.3 (the user, 27 Dec): below Ultra, a kill's weapon XP x the square root of the enemy health this run
         * puts on, counted from the first playthrough's (Hardcore's own x1.5 stays a cut): Casual CM2 x2, CM3 x2.45 */
        if (!last_version(i) && !giant_clank() && SE_UP(SED_XP_CATCHUP)) { /* a held run (figure 1) gets none */
            float more = figure(0) / CURVES[g_mode == 2][0].run[0];
            if (more > 1.0f) w[i] = (int64_t)((float)w[i] * sqrtf_(more) + 0.5f);
        }
    }
    if (*h > 0) {
        if (g_xp_barlow && g_level == 4) *h = share(*h, 85, 100);
        if (g_mode == 2 && !giant_clank() && SE_UP(SED_XP_HARDCORE)) *h = share(*h, (int32_t)rd32(R(D->progress) + 8u) >= 40 ? 30 : 60, 100); /* max health */
    }
}
static void xp_before(void) {
    int i;
    for (i = 0; i < ITEM_COUNT; i++) g_xp_was[i] = (int32_t)rd32(R(D->exp) + 4u * (uint32_t)i);
    g_hxp_was = (int32_t)rd32(health_xp_at());
}
static void xp_after(uint32_t moby, int item) {
    int64_t h, w[ITEM_COUNT];
    int i, any = 0, fh = 0, fw = 0; /* 1.1.1: filtered: written even at 0, so a filter's 0 is none */
    h = (int64_t)(int32_t)rd32(health_xp_at()) - g_hxp_was;
    for (i = 0; i < ITEM_COUNT; i++) any |= (w[i] = (int64_t)(int32_t)rd32(R(D->exp) + 4u * (uint32_t)i) - g_xp_was[i]) > 0;
    if (h <= 0 && !any) return;
    { /* 1.1.1: what the game gave, for other mods' filters (api.h) */
        int64_t h0 = h, w0[ITEM_COUNT];
        for (i = 0; i < ITEM_COUNT; i++) w0[i] = w[i];
        if (SE_UP(SED_XP_RUN_KILLS)) rk_raise(w); /* 1.0.3: this run's kills, not the save's (runkills.h) */
        xp_shape(in_ram(moby) ? rd16(moby + 0xAA) : -2, &h, w, item);
        if (h > 0 && (fh = se_filtered(SE_FILTER_HEALTH_XP)) != 0) h = se_i32(se_filter(SE_FILTER_HEALTH_XP, 0, (int32_t)h0, (double)h));
        if ((fw = se_filtered(SE_FILTER_WEAPON_XP)) != 0)
            for (i = 0; i < ITEM_COUNT; i++)
                if (w[i] > 0) w[i] = se_i32(se_filter(SE_FILTER_WEAPON_XP, (uint32_t)i, (int32_t)w0[i], (double)w[i]));
        if (fh && h < 0) h = 0;
        for (i = 0; fw && i < ITEM_COUNT; i++)
            if (w0[i] > 0 && w[i] <= 0) w[i] = 0, wr32(R(D->exp) + 4u * (uint32_t)i, (uint32_t)g_xp_was[i]);
    }
    if (h > 0 || fh) wr32(health_xp_at(), (uint32_t)(g_hxp_was + (int32_t)h));
    for (i = 0; i < ITEM_COUNT; i++)
        if (w[i] > 0) wr32(R(D->exp) + 4u * (uint32_t)i, (uint32_t)(g_xp_was[i] + (int32_t)w[i]));
}
/* XP given by the mod (the mech, an arena boss's first kill): to Ratchet and the weapon in hand (one
 * of the 24 tier weapons), then Barlow's and Hardcore's rules as a kill's */
static void xp_award(int64_t total) {
    int64_t h = total, w[ITEM_COUNT];
    int i, held = (int32_t)rd32(D->hero + 0x1248u);
    for (i = 0; i < ITEM_COUNT; i++) w[i] = 0;
    if (held > 0 && held < ITEM_COUNT && tw_of(held) >= 0) w[held] = h;
    xp_shape(-1, &h, w, held);
    wr32(health_xp_at(), rd32(health_xp_at()) + (uint32_t)h);
    for (i = 0; i < ITEM_COUNT; i++)
        if (w[i] > 0) wr32(R(D->exp) + 4u * (uint32_t)i, rd32(R(D->exp) + 4u * (uint32_t)i) + (uint32_t)w[i]);
}
/* Chainblade and the B2 Brawler never go through the game's kill (SetDeathBits): Chainblade is reset
 * to idle as its damage state turns 2 (chainblade_handle_hits), the B2 Brawler's head pays its own
 * bolts. Their health (vars +0x20: 80 and 100 on the legs, the 0.0.4 log) is watched instead; its fall
 * to 0 is the first kill when the save hasn't had it (g_arena_first). */
static float g_arena_was[2] = {-1.0f, -1.0f};
static int g_arena_level = -2;
/* 0.0.74 (the user, 20 Dec: "isn't working"): the 19 Dec 19:02 log has both first defeats paid at Maktar's
 * load, before any fight (their health word going from its set-up value to 0), which spent each save's one
 * pay. A defeat now counts only within 5 s of a hit the boss read (hit_divide marks it: g_arena_hit). */
static void arena_tick(void) {
    static const int16_t CLS[2] = {2552, 2628};
    uint32_t m, end, v;
    int k;
    if (g_arena_level != g_level) g_arena_level = g_level, g_arena_was[0] = g_arena_was[1] = -1.0f;
    if (g_level != 2 || !g_xp_arena) return;
    for (k = 0; k < 2; k++) {
        float hp = -1.0f;
        int b = 1 << k;
        end = moby_end();
        for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
            if (rd16(m + 0xAA) == CLS[k] && rd8(m + 0x20) < 0x80 && in_ram(v = rd32(m + 0x68))) { hp = rdf(v + 0x20); break; }
        if (g_arena_was[k] > 0.0f && hp <= 0.0f && hp > -1000.0f && !(g_arena_first & b) && g_now - g_arena_hit[k] <= 5 * SECOND) {
            g_arena_first |= (uint8_t)b;
            xp_award(sm1_xp() * 3 / 2);
            log_(k ? "B2 Brawler's first defeat: its XP given" : "Chainblade's first defeat: its XP given", 0);
        }
        if (hp != -1.0f) g_arena_was[k] = hp;
    }
}
/* Snivelak's mech: 4 x Swamp Monster I's XP to the weapon in hand and Ratchet as it goes down */
static uint32_t g_mech;
static int g_mech_state = -1, g_mech_level = -2;
static void mech_tick(void) {
    uint32_t m, end;
    int s;
    if (g_mech_level != g_level) g_mech_level = g_level, g_mech = 0, g_mech_state = -1;
    if (g_level != 16 || !g_xp_mech) return;
    if (!g_mech || !in_ram(g_mech) || rd16(g_mech + 0xAA) != 3961) {
        g_mech = 0, end = moby_end();
        for (m = moby_base(); in_ram(m) && m + 0x100u <= end && !g_mech; m += 0x100u)
            if (rd16(m + 0xAA) == 3961 && rd8(m + 0x20) < 0x80) g_mech = m, g_mech_state = rd8(m + 0x20);
        return;
    }
    s = rd8(g_mech + 0x20);
    if (s == 17 && g_mech_state != 17 && g_mech_state >= 0) {
        xp_award(sm1_xp() * 4);
        log_("Snivelak's mech down: its XP given", 0);
    }
    g_mech_state = s;
}
/* The Spiderbot Glove, Synthenoid, Clank Zapper: half the goal (+0x6C) below their last version */
static int32_t g_goal_own[256];
static uint8_t g_goal_seen[256];
static void goals_tick(void) {
    static const uint8_t HALF[3] = {32, 31, 9};
    int k;
    if (!g_table) return;
    for (k = 0; k < 3; k++) {
        int item = HALF[k], row = rd8(g_slot + (uint32_t)item);
        uint32_t r = g_table + (uint32_t)row * ROW_BYTES;
        int32_t now = (int32_t)rd32(r + 0x6C);
        if (!owns(item) || last_version(item)) continue;
        if (!g_goal_seen[row] || (now != g_goal_own[row] && now != g_goal_own[row] / 2)) g_goal_seen[row] = 1, g_goal_own[row] = now;
        row_w32(r, 0x6C, (uint32_t)(g_xp_half ? g_goal_own[row] / 2 : g_goal_own[row]));
    }
}

/* --- after a load: 300 frames of play ------------------------------------------------------------- */
static int g_prompt_on, g_prompt_text, g_ask, g_ask_n, g_prompt_at;
static volatile int g_pick; /* 1 X (Casual), 2 Circle (Hardcore), from the pad */
static const char* const MSG_FN[3] = {"func_002B0A18", "func_002B1880", "func_002B1588"}; /* value_set_entry_by_index */
/* The banner (value_set_entry_by_index's text panel): g_resident_data_base + 0x36F28 + this; its
 * TextBox: +0 its position (a pointer to x, y), +0x1B0 lines, +0x1B8 frames left, +0x1D4 widest line,
 * +0x1D8 the lines (30 pointers). Read from each disc's func_0029CC98 / msg_box_init_short /
 * LayoutTextBoxLines (v2.00 and PAL from their executables: the decomp names v1.01's addresses only). */
static const uint32_t RESIDENT[3] = {0x1A8CFC, 0x1A8D04, 0x1A8DAC}, BANNER[3] = {0x36F28 + 0x1D6C, 0x36F28 + 0x1D8C, 0x36F28 + 0x1D8C};
/* g_subtitle_history +0x84: set as the "Progress is saving" box closes (UpdateModalState mode 2),
 * cleared by a new game, kept into Challenge Mode (records); the same instructions on each disc. */
/* snd_play_from_global_bank (v1.01's name; v2.00 and PAL by masked match in their executables):
 * sound 18 is the pause menu's, as it opens a page and as an item is chosen (002CAB00, 002C7748) */
static const char* const SOUND_FN[3] = {"func_002E5E58", "func_002E6C90", "func_002E6C28"};
static void pause_sound(void) {
    typedef int (*snd_fn)(int32_t, uint32_t, uint32_t);
    snd_fn f = (snd_fn)g_api->function(SOUND_FN[D - DISCS]);
    if (f) f(0x12, 0, 0);
}
/* \x10 Cross, \x11 Circle (the game's own button art: "\x11 Challenge Mode" in Yeedil's text, "\x10 Select",
 * "\x13 to dive and \x10 to rise"); \x01 a line break (the Gold weapons' purchase text). */
/* The prompt, a line each (the user's breaks, 12 Dec; two empty lines before the options). */
static const char* const PROMPT[] = {
    "In Slim's Endgame, you get the choice", "of Casual or Hardcore Mode.", "",
    "In Casual Mode, changes to the game's", "difficulty only take effect from Challenge",
    "Mode 2 and beyond, with the exception of", "tougher bosses in every playthrough.", "",
    "In Hardcore Mode, every playthrough", "including the first is more difficult, including",
    "permanently slower XP gain for weapons and", "Nanotech. Boss buffs are also increased.", "",
    "Hardcore mode cannot be undone.", "", "",
    "\x10 Casual Mode", "\x11 Hardcore Mode"};
/* The Platinum vendor's refund question (the user's text, 13 Dec): asked as Triangle would open a
 * Platinum Weapons Vendor of a save with Platinum Bolts spent and no Platinum weapon. */
static const char* const REFUND[] = {
    "Slim's Endgame has detected that this save file", "has previously spent Platinum Bolts on weapons",
    "mods from the Endako, Tabora or Boldan Slim", "vendors. The combined price of all Platinum",
    "Weapons includes all 40 Platinum Bolts, so you", "will be unable to buy some (or all) of these",
    "weapons. Would you like to be refunded for your", "Platinum Bolts now, or do it later in the mod",
    "menu settings?", "", "",
    "\x10 Refund me now", "\x11 I'll do it when I want"};
/* 0.0.60 (the user's text, 17 Dec; broken to the first prompt's width): asked after the difficulty is
 * chosen, when the save is in Challenge Mode 2 or later (playthrough 3 on). Circle holds the mod's
 * enemy health, enemy damage and boss figures at x1 (the game's own) until the next run starts. */
static const char* const HOLD[] = {
    "Slim's Endgame has detected that your save file", "is in at least Playthrough 3. While you can",
    "continue if you like, you should be aware that", "the game will be much harder than you are used",
    "to playing, and you may quickly find yourself", "outmatched without some of the tools your",
    "resources can get you in this mod.", "",
    "You can choose to continue as intended or you", "can pause the difficulty increases for the",
    "current Challenge Mode run. Choosing to do so", "will allow you to continue the game in its usual",
    "Challenge Mode difficulty for the remainder of", "this Playthrough, allowing you to gear up with",
    "Platinum and Gold weapons, Hyper Upgrades, and", "prepare yourself for the difficulty spike when",
    "you next defeat Qwark and Slim's Endgame ramps", "up the difficulty for you.", "", "",
    "\x10 Continue as is", "\x11 Hold the difficulty until the next run"};
/* 0.0.61 (the user's text, 17 Dec; broken to the first prompt's width): NG++'s refund (ngpp.h), asked
 * once a save NG++ has tiers for is played with NG++ off, after the difficulty. */
static const char* const NGPP[] = {
    "Slim's Endgame has detected you have used NG++", "on this save and made some progress. If you",
    "like, this mod is capable of refunding you what", "you spent on NG++ items, since the two mods",
    "cannot be played together. This includes XP", "earned with your weapons and even Raritanium",
    "spent on NG++ ship upgrades.", "",
    "If you choose to be refunded and you have gained", "significant XP with NG++ weapons, that XP will be",
    "stored for you for those weapons and given back", "to you when you purchase the Hyper variant of",
    "that weapon and start progressing in Slim's", "Endgame's tiers.", "", "",
    "\x10 Refund me", "\x11 Continue without refund"};
static int g_ngpp_check, g_ngpp_at;
#define PROMPT_LINES (int)(sizeof PROMPT / sizeof PROMPT[0])
static const char* const* g_pl = PROMPT; /* the prompt up: its lines */
static int g_pn = PROMPT_LINES, g_prompt_kind; /* 0 the difficulty, 1 the refund, 2 the hold, 3 NG++'s refund, 4 the stats, 5 the congratulations (0.0.84) */
static void rs_prompt(void);
static int rs_unbroken(void); /* 0.0.94: this run's stats from its start, no death in them (runstats.h) */
static const char* g_box_text;

static void store_now(void) { /* the save's records under its clock now, as a save would */
    uint8_t clock[8];
    int k, zero = 1;
    for (k = 0; k < 8; k++) zero &= (clock[k] = rd8(D->clock + (uint32_t)k)) == 0;
    if (zero) return; /* a new game: kept when it is first saved */
    book_keep(clock);
    tiers_clock(2, clock, 0);
}
static int box_for(const char* text, int32_t frames) { /* the game's message box (the Gold Bolt's), its text the mod's */
    two_fn msg = (two_fn)g_api->function(MSG_FN[D - DISCS]);
    if (!msg) return 0;
    g_box_text = text, g_prompt_text = 1;
    msg(0x124B, frames);
    g_prompt_text = 0;
    return 1;
}
static void box(const char* text) { box_for(text, -1); }
/* The prompt: past the banner's 254 characters, so the game lays out a part and the mod points its
 * line table at the whole text (guest strings), its width the widest the game measured; moved down
 * so its 18 lines stay on screen; shown again each tick, so it never fades while it waits. */
static int g_prompt_w;
static uint32_t g_banner_pos; /* the box's place word the prompt moves, and what it was (put back as the prompt goes) */
static float g_banner_y;
static uint32_t banner(void) {
    uint32_t base = rd32(R(RESIDENT[D - DISCS]));
    return in_ram(base) ? base + BANNER[D - DISCS] : 0;
}
static void prompt_show(void) {
    char part[256];
    uint32_t b;
    int k, m, half;
    if (!g_guest_text || !(b = banner())) return;
    if (!g_prompt_w) { /* the widest line, measured by the game a part at a time */
        for (k = 0; k < g_pn; ) {
            m = 0;
            for (; k < g_pn && m + 60 < 250; k++) {
                const char* q;
                for (q = g_pl[k]; *q; q++) part[m++] = *q;
                part[m++] = 1;
            }
            part[m ? m - 1 : 0] = 0;
            if (!box_for(part, 1 << 30)) return;
            if ((int32_t)rd32(b + 0x1D4) > g_prompt_w) g_prompt_w = (int32_t)rd32(b + 0x1D4);
        }
    }
    if (!box_for(g_pl[0], 1 << 30)) return;
    for (k = 0; k < g_pn; k++) {
        openrac_gaddr g = g_guest_text(g_mod, g_pl[k]);
        if (!g) return; /* left as the game laid it out */
        wr32(b + 0x1D8 + 4u * (uint32_t)k, (uint32_t)g);
    }
    wr32(b + 0x1B0, (uint32_t)g_pn);
    wr32(b + 0x1D4, (uint32_t)g_prompt_w);
    half = g_pn * 8 + 6; /* text_panel_update_fade's half height */
    if (in_ram(rd32(b))) {
        if (!g_banner_pos) g_banner_pos = rd32(b) + 4u, g_banner_y = rdf(g_banner_pos);
        wrf(rd32(b) + 4u, (float)(half + 12 > 123 ? half + 12 : 123));
    }
}
/* text_by_id: the box's text while the mod asks for it */
static openrac_gaddr endgame_text(void) { return g_prompt_text && g_guest_text ? g_guest_text(g_mod, g_box_text) : 0; }


/* 0.0.64: the prompt taken down: its box gone at once (wr32 +0x1B8 = 0, as the refund's), its place back. 0.0.63 left
 * the box up, with no buttons to answer it, when the prompt went because the save's mode turned up (the user: on a
 * Hardcore save, entering CM3, a choice box he could neither answer nor close). */
static void prompt_close(void) {
    uint32_t b = banner();
    if (b) wr32(b + 0x1B8, 0);
    if (g_banner_pos) wrf(g_banner_pos, g_banner_y), g_banner_pos = 0;
    g_prompt_on = 0, g_pick = 0;
}
/* 0.0.64: a Challenge Mode game whose save the mod doesn't know yet: its clock still zero (the new run starts
 * from nothing; the last save's book comes over once the game stamps the clock, watch_clock). Its mode isn't
 * known until then, so the difficulty isn't asked. */
static int clock_unknown(void) {
    int k, zero = 1;
    for (k = 0; k < 8; k++) zero &= rd8(D->clock + (uint32_t)k) == 0;
    return zero && cycle() > 0;
}
/* 0.0.83: the "Progress is saving" box itself: g_modal_state (D_001BAC80; v2.00 -0x80, PAL as v1.01: OpenRAC's
 * data_moves) +0x40 the modal's mode, 2 that box (UpdateModalState). 0.0.10-0.0.82 took any dialog closing
 * (the title's menus too) or g_subtitle_history +0x84, which the game sets once and never clears, so the
 * count could start before the game did and the prompt came early (the user, 23 Dec: before Ratchet
 * reached the ship). */
static const uint32_t MODAL[3] = {0x1BAC80u, 0x1BAC00u, 0x1BAC80u};
static int g_box_seen, g_save_up, g_ask_level = -3;
/* 0.0.94: g_arm_load, the game armed is a save loaded (its clock not zero): its 150 frames count from the load, no
 * box to wait for (0.0.83-0.0.93 waited for a save box after a load too, so a save loaded without a choice was asked
 * only once the game next saved: the user, 23 Dec, "sometimes no prompt"). g_ask_had_mode: the save had a mode as it
 * was asked (asked again: a new version of the mod, g_asked_ver). */
static int g_ask_had_mode;
/* The save's mode set, as the prompt's pick sets it (1.1.1: also other mods' set_mode, api.h): the book at once, and
 * the listeners told */
static void mode_set(int pick) {
    int was = g_mode;
    g_mode = (uint8_t)pick;
    g_asked_ver = se_ver();
    /* 0.0.94 (the user, 23 Dec): Deathless is no choice of its own: a Hardcore run with no death since it began
     * (its stats counted from its start: a new game, a new run) is Deathless until one (rs_death); a run the
     * mod met part way through can't say, so it isn't. Asked again (a new version): Hardcore kept keeps its
     * Deathless as it was; Casual made Hardcore part way through is Hardcore without this run's rewards (3). */
    if (g_mode != 2) g_deathless = 0;
    else if (was == 1) g_deathless = 3;
    else if (was != 2 || !g_deathless) g_deathless = rs_unbroken() ? 1 : 2;
    store_now();
    log_(g_mode != 2 ? "Casual Mode chosen" : g_deathless == 1 ? "Hardcore Mode chosen (Deathless so far)" :
         g_deathless == 3 ? "Hardcore Mode chosen (from Casual part way through: no rewards this run)" : "Hardcore Mode chosen (not Deathless: a death, or met part way)", 0);
    se_event(SE_EVENT_MODE, g_mode, 0);
}
static void endgame_tick(void) {
    int mode = (int32_t)rd32(R(D->game_mode));
    if (g_ask && g_ask_level != g_level) g_ask_level = g_level, g_box_seen = 0, g_ask_n = 0, g_save_up = 0; /* each level waits for its own box */
    if (mode == 4 && (int32_t)rd32(R(MODAL[D - DISCS]) + 0x40u) == 2) g_save_up = 1;
    else if (mode == 0 && g_save_up) g_save_up = 0, g_box_seen = g_ask;
    if (mode != 0 || !in_ram(hero_moby())) return;
    if (g_arm && !g_ctrl) { /* a load or new game */
        g_ask = 1, g_ask_n = 0, g_box_seen = g_arm_load, g_ask_level = g_level;
        log_(g_arm_load ? "prompt: a save loaded" : "prompt: waiting for the save box", 0);
    }
    if (g_arm && ++g_ctrl >= 300) g_arm = 0;
    /* the prompt's 150 frames of play (game mode 0: not paused, no dialog) count from the "Progress is
     * saving" box closing: the game's flag, or a dialog (game mode 4) the mod saw close since */
    if (g_ask && !g_ask_n && g_box_seen) log_("prompt: counting 150 frames of play", 0);
    /* 1.0.6 (the user: still too early, before the save / load box had closed): the 150 frames are of play with
     * Ratchet in control only (play_status PLAYING: no scene, the ship's landing included, no menu or dialog), and
     * any of those on the way starts them again, so the prompt comes 150 frames after the last of them closes */
    if (g_ask && g_box_seen && g_api->play_status) {
        openrac_play_status ps;
        int k;
        for (k = 0; k < (int)sizeof ps; k++) ((uint8_t*)&ps)[k] = 0;
        ps.size = sizeof ps;
        if (g_api->play_status(&ps) == OPENRAC_HOOK_OK && ps.phase != OPENRAC_PLAY_PLAYING) g_ask_n = 0;
    }
    if (g_ask && g_box_seen && ++g_ask_n >= 150 && !g_prompt_on && !(!g_mode && clock_unknown())) {
        g_ask = 0;
        if ((!g_mode || g_asked_ver != se_ver()) && SE_UP(SED_PROMPT)) { /* 1.1.1: unless another mod has stood it down */
            g_ask_had_mode = g_mode;
            g_pl = PROMPT, g_pn = PROMPT_LINES, g_prompt_kind = 0, g_prompt_on = 1, g_pick = 0, g_prompt_w = 0, g_prompt_at = g_now, pause_sound();
            log_(g_mode ? "difficulty asked again (this version of Slim's Endgame hasn't asked this save)" : "difficulty asked", 0);
        } else g_ngpp_check = 1, g_ngpp_at = g_now;
    }
    if (g_ngpp_check && !g_prompt_on && g_now - g_ngpp_at >= 0) { /* 0.0.61: NG++'s refund, once a save */
        g_ngpp_check = 0;
        if (ngpp_due()) {
            g_pl = NGPP, g_pn = (int)(sizeof NGPP / sizeof NGPP[0]), g_prompt_kind = 3;
            g_prompt_on = 1, g_pick = 0, g_prompt_w = 0, g_prompt_at = g_now;
            pause_sound();
            log_("NG++ refund asked", 0);
        }
    }
    if (!g_prompt_on) return;
    if (g_prompt_kind == 1) {
        if (g_pick) {
            uint32_t b = banner();
            if (g_pick == 1) slim_refund_now(), log_("refund prompt: Platinum Bolts refunded", 0);
            else log_("refund prompt: later", 0);
            if (b) wr32(b + 0x1B8, 0); /* the box goes at once (0.0.18 left it up with its frames to run) */
            if (g_banner_pos) wrf(g_banner_pos, g_banner_y), g_banner_pos = 0; /* its place back (0.0.28) */
            g_prompt_on = 0, g_pick = 0;
            pause_sound();
            return;
        }
        prompt_show();
        return;
    }
    if (g_prompt_kind == 3) {
        if (g_pick) {
            int refund = g_pick == 1;
            prompt_close(); /* 0.0.64: the box goes (declined, nothing replaced it) */
            pause_sound();
            if (refund) ngpp_refund();
            else log_("NG++ refund declined", 0);
            g_ngpp_asked = 1;
            store_now();
            if (refund) box("NG++ purchases refunded");
            return;
        }
        prompt_show();
        return;
    }
    if (g_prompt_kind == 2) { /* 0.0.60: hold the difficulty for this run, or not */
        if (g_pick) {
            if (g_pick == 2) g_dhold = (uint8_t)(cycle() + 1);
            else if (g_dhold == (uint8_t)(cycle() + 1)) g_dhold = 0; /* 0.0.94: asked again, "Continue as is" ends this run's hold */
            se_event(SE_EVENT_HOLD, g_dhold == (uint8_t)(cycle() + 1), 0);
            if (g_banner_pos) wrf(g_banner_pos, g_banner_y), g_banner_pos = 0;
            g_prompt_on = 0, g_pick = 0;
            pause_sound();
            store_now();
            box(g_mode == 2 ? (g_dhold ? "Hardcore Mode chosen\x01" "Difficulty held until the next run" : "Hardcore Mode chosen")
                            : (g_dhold ? "Casual Mode chosen\x01" "Difficulty held until the next run" : "Casual Mode chosen"));
            log_(g_dhold ? "difficulty held until the next run" : "difficulty not held", 0);
            g_ngpp_check = 1, g_ngpp_at = g_now + 240; /* after the box */
            return;
        }
        prompt_show();
        return;
    }
    if (g_prompt_kind >= 4) { rs_prompt(); return; } /* 0.0.84: the playthrough's stats, the congratulations (runstats.h) */
    if (g_mode && !g_ask_had_mode) { /* the save's mode turned up while asked (a Challenge Mode run's book came over): the box goes */
        prompt_close();
        pause_sound();
        log_("difficulty prompt withdrawn: the save has its mode", 0);
        return;
    }
    if (g_pick) {
        if (g_banner_pos) wrf(g_banner_pos, g_banner_y), g_banner_pos = 0; /* the box's place back (0.0.28) */
        g_prompt_on = 0;
        pause_sound();
        mode_set(g_pick), g_pick = 0;
        if (cycle() >= 2) { /* playthrough 3 on: the hold asked next (its own presses, after 50 ticks) */
            g_pl = HOLD, g_pn = (int)(sizeof HOLD / sizeof HOLD[0]), g_prompt_kind = 2;
            g_prompt_on = 1, g_prompt_w = 0, g_prompt_at = g_now;
            log_("difficulty hold asked", 0);
            return;
        }
        box(g_mode == 2 ? "Hardcore Mode chosen" : "Casual Mode chosen");
        g_ngpp_check = 1, g_ngpp_at = g_now + 240; /* after the box */
        return;
    }
    prompt_show();
}
static int g_refund_level = -2;
static int refund_due(void) { /* once a level visit: no Platinum weapon, Platinum Bolts spent */
    int i;
    int platinum = 0;
    if (g_pv_kind == 2 || g_refund_level == g_level || g_prompt_on || !rd8(D->pb_spent)) return 0;
    /* 0.0.32: spent past what its Platinum weapons cost (the rest went on Slim's mods), as the refund
     * itself counts (0.0.18-0.0.31 asked only with no Platinum weapon at all) */
    for (i = 0; i < 16; i++) if (g_platinum & bit(ITEMS[i])) platinum += pb_cost(ITEMS[i]);
    return rd8(D->pb_spent) > platinum;
}
static void refund_ask(void) {
    g_refund_level = g_level;
    g_pl = REFUND, g_pn = (int)(sizeof REFUND / sizeof REFUND[0]), g_prompt_kind = 1;
    g_prompt_on = 1, g_pick = 0, g_prompt_w = 0, g_prompt_at = g_now;
    pause_sound();
    log_("refund prompt: asked at the Platinum Weapons Vendor", 0);
}
/* pad: X and Circle are the prompt's while it is up */
static void endgame_pad(uint8_t* report, int size) {
    static int was_x, was_o, hold;
    int x, o;
    x = !(report[1] & 0x40u), o = !(report[1] & 0x20u);
    if (hold && !g_prompt_on) { /* 0.0.36: the press that answered it, kept from the game until let go (it jumped) */
        if (x || o) report[1] |= 0x60u;
        else hold = 0;
    }
    if (!g_prompt_on || !D || (int32_t)rd32(R(D->game_mode)) != 0) { was_x = was_o = 1; return; } /* menus keep theirs */
    hold = 1;
    if (g_now - g_prompt_at >= 50) { /* presses refused for its first 50 ticks */
        if (x && !was_x && !g_pick) g_pick = 1;
        else if (o && !was_o && !g_pick && g_prompt_kind < 4) g_pick = 2; /* 0.0.84: the stats and congratulations: X only */
    }
    was_x = x, was_o = o;
    /* while it is up the game gets no input: every button up, the sticks centred, no pressure */
    {
        int k;
        for (k = 0; k < size; k++) report[k] = k < 2 ? 0xFFu : k < 6 ? 0x80u : 0u;
    }
}
