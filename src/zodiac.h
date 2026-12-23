/* --- the Zodiac (0.0.65-0.0.66, the user's, 19 Dec) ----------------------------------------------- *
 * The game's pulse (charging_weapon_update, L00_00408E58, the gun class 3784): its state 3 runs for the
 * pvars +4 timer (5 ticks, PAL 4), each tick SelectBestTargetInCone from the gun, 40 units, among the
 * enemies drawn last frame; one at 100 health or less is killed outright (SetDeathBits(m, 0, 3)), a
 * bigger one loses 20 a tick, and neither reads the weapon's damage figure. In Challenge Mode that kills
 * anything up to 180 health in one pulse (100 + 4 x 20) and takes 100 off anything bigger.
 *
 * zodiac_real_damage (0.0.66): the mod runs the pulse instead. As the gun turns to state 3 (seen in
 * Hero_Update, after the mobys' updates, in the game's own tick) it is put in state 6, which its update
 * passes over, and for the pulse's ticks every enemy in range (40 units, the target record's height
 * as the game's pick has it; drawn last frame, or with zodiac_all_around anywhere in sight) takes one
 * real hit a pulse of 1.8 x the weapon's damage figure (row +0x70: 100 for the standard Zodiac, so 180,
 * what the game's pulse kills; its tiers' figures above), through the game's hit, so the difficulty's
 * and bosses' division apply as to any weapon. The game's own touches stay: its spark at each enemy hit,
 * Swamp Monster I's arm and eye and the Dune Monster's states, its sound and 1 ammo as the pulse ends.
 * A target record's +0x0E of 3 is the game's "not for the Zodiac": left alone.
 * zodiac_all_around (0.0.65): without the mod's pulse, weapon_ignore_culling(43) (interface 1.30).
 * 0.0.74 (the user, 20 Dec): xp_zodiac_kills (0.0.65: its kills credited to it, +10% XP a kill compounding)
 * is gone. The mod's pulse hits as the Zodiac's gun, so the game gives a kill's XP to the Zodiac itself
 * (target record +0x17 from moby_get_kind_slot of the hit's source), at the game's own rate. */
#define ZODIAC 43
#define ZODIAC_GUN 3784
#define ZOD_MAX 96
#define ZOD_OURS 6        /* the gun's state while the mod runs its pulse: no branch of its update */
#define ZOD_RANGE 40.0f
#define ZOD_FACTOR 1.8f   /* the pulse's hit: x the damage figure (180 for the standard Zodiac) */
static int g_zod_all = -1, g_zod_all_on, g_zod_real;
static uint32_t g_zod_gun;           /* the held Zodiac's gun, found while it is in hand */
static uint32_t g_zod_hit[ZOD_MAX];  /* the enemies this pulse hit (once a pulse) */
static int g_zod_n;
static int g_zp_left, g_zp_any, g_zp_seen; /* the mod's pulse: ticks left, an enemy hit, the tick it last ran */
static float g_zp_dmg;
static const char* const ZOD_SOUND_FN[3] = {"func_002E5CF8", "func_002E6B30", "func_002E6AC8"}; /* PlayMobySound */
static const char* const ZOD_LINE_FN[3] = {"func_002761F8", "func_00276208", "func_00276098"};  /* CollLine */
static const uint32_t ZOD_SPARK[3][31] = { /* spark_effect_spawn (func_L00_00416F68) by level */
    {0x416F68u, 0x41A230u, 0x442AD0u, 0x428BE0u, 0x459938u, 0x42FA18u, 0x468048u, 0x413EB0u, 0x432ED0u, 0x425CA8u, 0x431848u,
     0x477CB0u, 0x42D688u, 0x429800u, 0x435590u, 0x43C3B0u, 0x4224E8u, 0x424020u, 0x444610u, 0x427198u, 0x44E6D8u, 0,
     0x418A30u, 0x42E068u, 0x3F7770u, 0x420BC0u, 0x40A178u, 0, 0, 0, 0x41BD78u},
    {0x418468u, 0x41B7B0u, 0x444318u, 0x42A2B8u, 0x45B0E8u, 0x4317A0u, 0x469660u, 0x415260u, 0x434538u, 0x4271A8u, 0x433588u,
     0x479768u, 0x42EAF0u, 0x42ACD8u, 0x436B70u, 0x43E170u, 0x423920u, 0x4256B0u, 0x445B00u, 0x4284C8u, 0x44FC20u, 0,
     0x419F30u, 0x42F568u, 0x3F8C68u, 0x422160u, 0x40B718u, 0, 0, 0, 0x41C3F8u},
    {0x41C0E0u, 0x41F970u, 0x448818u, 0x42E438u, 0x45F7E8u, 0x435890u, 0x46D6C8u, 0x419058u, 0x4389A0u, 0x42B728u, 0x437898u,
     0x47E370u, 0x432F10u, 0x42EC20u, 0x43B228u, 0x442360u, 0x427BB8u, 0x429B50u, 0x449D88u, 0x42CB90u, 0x4545E0u, 0,
     0x41DC68u, 0x433820u, 0x3FC5A8u, 0x425EB8u, 0x40F440u, 0, 0, 0, 0x421498u}};
typedef uint32_t (*zspark_fn)(uint32_t pos, int32_t kind, uint32_t parent);
typedef int32_t (*zsound_fn)(int32_t id, int32_t arg, uint32_t moby);
typedef int32_t (*zline_fn)(uint32_t from, uint32_t to, int32_t flags, uint32_t skip, int32_t out);

static void zodiac_culling(int on) {
    g_zod_all_on = on;
    if (on == g_zod_all) return;
    g_zod_all = on;
    if (g_api->api_minor < 30 || g_api->size < offsetof(openrac_api, weapon_ignore_culling) + sizeof(void*) ||
        !g_api->weapon_ignore_culling) {
        log_("OpenRAC older than mod interface 1.30: the game's Zodiac pulse hits what is on screen only", 0);
        return;
    }
    log_(g_api->weapon_ignore_culling(g_mod, ZODIAC, on) != OPENRAC_OK ? "Zodiac: the port refused the off-screen hits"
         : on ? "Zodiac: hits off screen and behind Ratchet too" : "Zodiac: hits on screen only (the game's)", 0);
}
static int zodiac_gun_ok(void) { return g_zod_gun && in_ram(g_zod_gun) && rd16(g_zod_gun + 0xAA) == ZODIAC_GUN; }
static int zodiac_pulsing(void) { return zodiac_gun_ok() && rd8(g_zod_gun + 0x20) == 3; }
/* The enemy's target record (ryno_info: pvars[0] when +0x34 & 0x20): +0 health, +0x0E the game's Zodiac byte,
 * +0x10 its aim height, +0x17 the weapon that last hit it. */
static int zodiac_listed(uint32_t m) {
    int i;
    for (i = 0; i < g_zod_n; i++) if (g_zod_hit[i] == m) return i;
    return -1;
}
/* The mod's pulse: its hit on one enemy (a request as the game's shots fill one: their direction and
 * marker, the gun as the source, the weapon flag, its strength), then the game's spark there. */
static void zodiac_hit(uint32_t m, uint32_t info, uint32_t room, const float* o, zspark_fn spark) {
    uint32_t req = room + 0x20u, k;
    float p[3], d[3], l;
    p[0] = rdf(m + 0x10), p[1] = rdf(m + 0x14), p[2] = rdf(m + 0x18) + rdf(info + 0x10u);
    d[0] = p[0] - o[0], d[1] = p[1] - o[1], d[2] = p[2] - o[2];
    l = sqrtf_(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    for (k = 0; k < 0x40u; k += 4u) wr32(req + k, 0);
    if (l > 0.0f) wrf(req, d[0] / l), wrf(req + 4u, d[1] / l), wrf(req + 8u, d[2] / l);
    wrf(req + 0xCu, 5627.925f);
    wr32(req + HIT_SOURCE, g_zod_gun);
    wr32(req + 0x14u, 0x10000u);
    wr8(req + 0x18u, 1), wr8(req + 0x19u, 1);
    wr16(req + 0x1Au, ZODIAC_GUN);
    wrf(req + HIT_DAMAGE, g_zp_dmg);
    wr32(req + 0x20u, 1);
    g_posting++;
    post_scaled(m, req);
    g_posting--;
    if (spark) {
        wrf(room + 0x10u, p[0]), wrf(room + 0x14u, p[1]), wrf(room + 0x18u, rdf(m + 0x18) + rdf(info + 0x10u) * 1.5f), wrf(room + 0x1Cu, 1.0f);
        spark(room + 0x10u, 0, 0);
    }
}
/* One tick of the mod's pulse: the game pick's enemies (a target record with health, an enemy's class
 * record, not the "special" classes 500-540), within 40 units of the gun, drawn last frame or (all
 * around) in sight; each hit once a pulse, at most 32 a tick as the game's list. */
static void zodiac_step(void) {
    uint32_t m, end = moby_end(), room, info;
    openrac_gaddr saved = 0;
    int n = 0, lv = g_api->loaded_level(), c;
    float o[3], dx, dy, dz, d2;
    zspark_fn spark = lv >= 0 && lv <= 30 && lv == g_level && ZOD_SPARK[D - DISCS][lv] ? (zspark_fn)g_api->function_at(ZOD_SPARK[D - DISCS][lv]) : 0;
    zline_fn line = g_zod_all_on ? (zline_fn)g_api->function(ZOD_LINE_FN[D - DISCS]) : 0;
    o[0] = rdf(g_zod_gun + 0x10), o[1] = rdf(g_zod_gun + 0x14), o[2] = rdf(g_zod_gun + 0x18);
    room = g_api->stack_push(0x60u, &saved);
    if (!room) return;
    wrf(room, o[0]), wrf(room + 4u, o[1]), wrf(room + 8u, o[2]), wrf(room + 0xCu, 1.0f);
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end && n < 32; m += 0x100u) {
        uint32_t cls;
        int st;
        if (!live(m) || m == hero_moby() || (!rd8(m + 0x31) && !line)) continue;
        c = rd16(m + 0xAA);
        if (c >= 500 && c < 541) continue;
        if (!(info = ryno_info(m)) || !(rdf(info) > 0.0f)) continue;
        if (!in_ram(cls = rd32(m + 0x24u)) || (int16_t)rd16(cls + 0x46u) != 5) continue;
        dx = rdf(m + 0x10) - o[0], dy = rdf(m + 0x14) - o[1], dz = rdf(m + 0x18) + rdf(info + 0x10u) - o[2];
        d2 = dx * dx + dy * dy + dz * dz;
        if (d2 > ZOD_RANGE * ZOD_RANGE || d2 < 0.01f) continue;
        if (!rd8(m + 0x31)) { /* off screen: in sight only (the game's line test, as the port's culling) */
            wrf(room + 0x10u, o[0] + dx), wrf(room + 0x14u, o[1] + dy), wrf(room + 0x18u, o[2] + dz), wrf(room + 0x1Cu, 1.0f);
            if (line(room, room + 0x10u, 18, m, 0)) continue;
        }
        n++;
        st = rd8(m + 0x20);
        if (st != 254 && st != 253) { /* the game's own touches */
            if (c == 0xA8D) wr8(m + 0x95, 9);     /* Swamp Monster I's arm */
            if (c == 0xA8E) wr8(m + 0x95, 7);     /* its eye */
            if (c == 0x1002) wr8(m + 0x20, 7);    /* the Dune Monster */
        }
        if (zodiac_listed(m) >= 0 || g_zod_n >= ZOD_MAX) continue;
        if (rd8(info + 0x0Eu) == 3) { /* the game's own exemption: logged once a class */
            static int16_t said[16];
            int k;
            for (k = 0; k < 16 && said[k] && said[k] != c; k++) {}
            if (k < 16 && !said[k]) {
                char b[64];
                int q = sappend(b, 0, sizeof b, "Zodiac: class ");
                said[k] = (int16_t)c, put_int(b, &q, c), q = sappend(b, q, sizeof b, " left alone (the game's exemption)"), b[q] = 0;
                log_(b, 0);
            }
            continue;
        }
        g_zod_hit[g_zod_n++] = m;
        zodiac_hit(m, info, room, o, spark);
        g_zp_any = 1;
    }
    g_api->stack_pop(saved);
}
/* The pulse's end, as the game's: its sound (2 a hit, 3 none), 1 ammo, the gun back to 0. */
static void zodiac_end(int sound) {
    uint32_t ammo = D->ammo + 4u * ZODIAC, vars;
    if (zodiac_gun_ok() && rd8(g_zod_gun + 0x20) == ZOD_OURS) {
        zsound_fn snd = sound ? (zsound_fn)g_api->function(ZOD_SOUND_FN[D - DISCS]) : 0;
        if (snd) snd(g_zp_any ? 2 : 3, 0, g_zod_gun);
        if ((vars = rd32(g_zod_gun + 0x68)) != 0) wr32(vars + 28u, 0);
        wr8(g_zod_gun + 0x20, 0);
    }
    if ((int32_t)rd32(ammo) > 0) wr32(ammo, rd32(ammo) - 1u);
    g_zp_left = 0;
}
/* In Hero_Update (the game's tick, after the mobys'): the pulse taken over as the gun turns to state 3,
 * then run for its ticks. */
static void zodiac_hero(void) {
    uint32_t vars;
    if (!g_zod_real || !D || (int32_t)rd32(R(D->game_mode)) != 0) return;
    if (!g_zp_left) {
        if (!zodiac_pulsing() || !(vars = rd32(g_zod_gun + 0x68))) return;
        g_zod_n = 0;
        g_zp_left = (int32_t)rd32(vars + 4u);
        if (g_zp_left < 1 || g_zp_left > 30) g_zp_left = 5;
        g_zp_any = 0, g_zp_dmg = ZOD_FACTOR * rdf(row_of(ZODIAC) + 0x70u);
        if (!(g_zp_dmg > 0.0f && g_zp_dmg < 100000.0f)) g_zp_dmg = ZOD_FACTOR * 100.0f;
        wr8(g_zod_gun + 0x20, ZOD_OURS);
    }
    if (!zodiac_gun_ok() || rd8(g_zod_gun + 0x20) != ZOD_OURS) { zodiac_end(0); return; } /* the gun gone */
    g_zp_seen = g_now;
    zodiac_step();
    if (--g_zp_left <= 0) zodiac_end(1);
}
/* Each tick (on_frame): the gun while the Zodiac is in hand. */
static void zodiac_tick(void) {
    uint32_t m, end;
    if ((int32_t)rd32(D->hero + 0x1248u) != ZODIAC) { if (!g_zp_left) g_zod_gun = 0; }
    else if (!zodiac_gun_ok()) {
        g_zod_gun = 0, end = moby_end();
        for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
            if (live(m) && rd16(m + 0xAA) == ZODIAC_GUN) { g_zod_gun = m; break; }
    }
    if (g_zp_left > 0 && g_now - g_zp_seen > 10) zodiac_end(0); /* Hero_Update stopped running it: let the gun go */
}
