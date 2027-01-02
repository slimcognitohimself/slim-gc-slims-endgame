/* --- the Clank Shocker's turret (0.0.85, the user's, 23 Dec) ------------------------------------------- *
 * From Hyper on (its tier 1 or more), a Clank Shocker use is 30 s of Miniturret fire from Clank, for one
 * ammo, in place of the game's zaps:
 * - a use: the hero's Shocker switch (hero +0x18D4, hero_update_lock_on_weapon_fire L00_002B2318) turning on.
 *   The game's zaps are held off (its wait, +0x18D8, kept at 120); after 30 s of play the switch is put off
 *   (as the Maktar arena does) until the next use. The one ammo is the game's, if its own count dropped as
 *   the switch came on; else the mod takes it (D->ammo, item 9).
 * - the turret: a real Miniturret (class 4966, made by the game's own spawn: moby_spawn_live), shrunk (0.0.88), kept at
 *   the point the Shocker's beam leaves from (hero +0x2010) and held in its idle state (6) so it never aims
 *   or fires by itself. Its update still runs, so its shots (part_add_trail_entry's trails, 100 for all
 *   turrets) fly, hit and draw as the game's.
 * - its shots: every 1 / (the Miniturret Glove's row +0x54) seconds (miniturret_fire_shot's wait) at the
 *   nearest enemy within the Kilonoid's range (the range kilonoid_fire_shot gives its target search, read
 *   from the level's code), all round Ratchet and up and down, camera or not, with no wall between; at the
 *   row's +0x50 speed, with the Miniturret's own shot sound (its sound 0) and muzzle flash (pvars +0x44).
 * - their damage: a sixth of the Clank Shocker's (its row +0x70) per hit (post_hit, before the difficulty).
 * - a use over: no more shots; the turret goes once its shots in flight are gone (pvars +0x64), at most 2 s.
 * 0.0.91: living targets only (ct_target), its sound 20% quieter (ct_fire), a use held while an arena has the
 * Shocker off (ct_tick). */
#define CT_ITEM 9
#define CT_CLASS 4966
static const uint32_t CT_TRAIL[3][31] = { /* part_add_trail_entry (func_00305438 / func_PAL_003066B8), each level's copy */
    {0x387FB8, 0x37CF68, 0x391670, 0x38D160, 0x3ACAF8, 0x39E548, 0x3CA458, 0x37DE50, 0x397578, 0x385090, 0x3A0C68, 0x39C950, 0x38CDE8, 0x390F90, 0x393750, 0x3A46E8, 0x381A00, 0x38A670, 0x3A5258, 0x384F10, 0x3A49F0, 0, 0x38A448, 0x38EA80, 0x37E080, 0x3971E8, 0x386390, 0, 0, 0, 0x389048},
    {0x389388, 0x37E2E8, 0x392AC0, 0x38E630, 0x3ADE78, 0x39F9B8, 0x3CB930, 0x37F0C0, 0x398958, 0x386390, 0x3A20D8, 0x39DE10, 0x38E050, 0x3923D8, 0x394BA8, 0x3A5B60, 0x382DD0, 0x38BAC0, 0x3A6608, 0x3860C0, 0x3A5DB8, 0, 0x38B818, 0x38FE50, 0x37F448, 0x398658, 0x3877E0, 0, 0, 0, 0x38A258},
    {0x38AFF8, 0x37FDA8, 0x3947C8, 0x3902E8, 0x3AFB48, 0x3A1678, 0x3CD520, 0x380CC0, 0x39A620, 0x388060, 0x3A3DB8, 0x39F9E0, 0x38FCF8, 0x393FA0, 0x396800, 0x3A7890, 0x384940, 0x38D700, 0x3A8218, 0x387CA8, 0x3A7BA0, 0, 0x38D400, 0x391A38, 0x380FC0, 0x39A268, 0x389470, 0, 0, 0, 0x38BFA8},
};
static const uint32_t CT_KILO[3][31] = { /* kilonoid_fire_shot (func_L00_003D40D8 / func_PAL_L00_003D8170) */
    {0x3D40D8, 0x3D6F88, 0x3EF3A8, 0x3DFF68, 0x3FF638, 0x3E32E8, 0x4166C0, 0x3C4CA8, 0x3E94A8, 0x3D6508, 0x3E3810, 0x3E7620, 0x3D7298, 0x3DBBC8, 0x3E2E38, 0x3ECBD8, 0x3CA190, 0x3DAA78, 0x3EFA88, 0x3D1A68, 0x3F13F8, 0, 0x3D72E0, 0x3DE850, 0x3BE088, 0x3DBF88, 0x3CB018, 0, 0, 0, 0x3D15D8},
    {0x3D5528, 0x3D83E8, 0x3F0918, 0x3E1578, 0x400AF8, 0x3E47D8, 0x417C18, 0x3C5F98, 0x3EA918, 0x3D7948, 0x3E4D00, 0x3E8B30, 0x3D8640, 0x3DD090, 0x3E4350, 0x3EE0D0, 0x3CB5F0, 0x3DC008, 0x3F0EC8, 0x3D2CA8, 0x3F28E0, 0, 0x3D8730, 0x3DFCA0, 0x3BF4D0, 0x3DD478, 0x3CC4F8, 0, 0, 0, 0x3D1B68},
    {0x3D8170, 0x3DB370, 0x3F3930, 0x3E4438, 0x403980, 0x3E7388, 0x41A8A8, 0x3C8AF8, 0x3EDB00, 0x3DA820, 0x3E78C0, 0x3EB6E8, 0x3DB348, 0x3DFC28, 0x3E71F8, 0x3F0E90, 0x3CE160, 0x3DF0E8, 0x3F3A58, 0x3D5B60, 0x3F56F0, 0, 0x3DB380, 0x3E2930, 0x3C1F18, 0x3DFF78, 0x3CF1B8, 0, 0, 0, 0x3D57E8},
};
typedef int (*sound_play_fn)(openrac_mod*, int, int, int);
static const uint32_t CT_SOUND[3][31] = { /* PlayMobySound (func_002E5CF8), each level's copy */
    {0x35F3A8, 0x355780, 0x366B30, 0x360A80, 0x382DF8, 0x371900, 0x3A0948, 0x355488, 0x36D8E0, 0x35C830, 0x373710, 0x373CC0, 0x364DF8, 0x368E50, 0x369AD0, 0x378070, 0x357288, 0x3629B8, 0x37B6B0, 0x35D3D8, 0x375480, 0, 0x362D38, 0x367450, 0x356A10, 0x36B940, 0x35ED98, 0, 0, 0, 0x35FDB0},
    {0x3605F0, 0x356978, 0x367DF8, 0x361DC8, 0x383FF0, 0x372B50, 0x3A1C98, 0x356570, 0x36EB38, 0x35D9A8, 0x374960, 0x374EB0, 0x365ED8, 0x36A110, 0x36ADA0, 0x3792C8, 0x3584D0, 0x363C80, 0x37C8D8, 0x35E400, 0x3766C0, 0, 0x363F80, 0x368698, 0x357C50, 0x36CB90, 0x360060, 0, 0, 0, 0x360E38},
    {0x361A50, 0x357C28, 0x3692D8, 0x3631A0, 0x3854B0, 0x373ED8, 0x3A3078, 0x357958, 0x36FFF0, 0x35EE68, 0x375CE8, 0x376310, 0x367360, 0x36B4C8, 0x36C180, 0x37A718, 0x359818, 0x3650B0, 0x37DCD8, 0x35F7D8, 0x377C58, 0, 0x365358, 0x369A70, 0x358FB8, 0x36DF18, 0x3614E0, 0, 0, 0, 0x362378},
};
/* 0.0.90 (the user, 23 Dec: about 2 shots a second, far slower than a Miniturret): a Miniturret's wait and shot speed
 * are its glove's row's (+0x54 shots a second, +0x50 speed), and with the Megaturret Glove owned that row is the
 * Megaturret's. The Miniturret's own: the first row of the glove's version chain (rows +0x4A the next). */
static uint32_t ct_mini_row(void) {
    int cur = rd8(g_slot + 41u), r, guard, found = 1;
    for (guard = 0; guard < 8 && found; guard++)
        for (r = 0, found = 0; r < 119; r++)
            if ((int16_t)rd16(g_table + (uint32_t)r * 0xE0u + 0x4Au) == cur && r != cur) { cur = r, found = 1; break; }
    return g_table + (uint32_t)cur * 0xE0u;
}
/* 0.0.90 (the user: not the damage it should be): the Shocker's zap takes its damage as the game's zap does
 * (L00_0040BA30): its row +0x70, or, once its row's +4 is set, the row the slot table's byte 0x49 names */
static float ct_shocker_damage(void) {
    uint32_t row = row_of(CT_ITEM);
    if (rd8(row + 4u)) row = g_table + (uint32_t)rd8(g_slot + 0x49u) * 0xE0u;
    return rdf(row + 0x70u);
}
static int g_ct_slot = -1, g_ct_left, g_ct_wait, g_ct_was_on, g_ct_ammo_at = -1, g_ct_ammo, g_ct_end, g_ct_level = -2, g_ct_paused;
static uint32_t g_ct_life;
static float g_ct_scale;
static float g_ct_range;
static int ct_on(void) { return SE_UP(SED_SHOCKER_TURRET) && g_tier[CT_ITEM] >= 1 && tiered(CT_ITEM); }
static void ct_range(void) { /* the Kilonoid's: kilonoid_fire_shot's three gp floats in a row (range, yaw, pitch) */
    uint32_t gp = D == &DISCS[2] ? 0x1AF070u : 0x1AEFF0u, f = CT_KILO[D - DISCS][g_level], w;
    int16_t off[48];
    int n = 0, k, j;
    g_ct_range = 0.0f;
    for (k = 0; f && k < 300 && n < 48; k++)
        if ((w = rd32(f + 4u * (uint32_t)k)) >> 26 == 0x31 && ((w >> 21) & 31) == 28) off[n++] = (int16_t)(w & 0xFFFFu);
    for (k = 0; k < n && g_ct_range == 0.0f; k++) {
        int b4 = 0, b8 = 0, before = 0;
        for (j = 0; j < n; j++) b4 |= off[j] == off[k] + 4, b8 |= off[j] == off[k] + 8, before |= off[j] == off[k] - 4;
        /* 0.0.90: the first of the run (0.0.85-0.0.89 could take the yaw's 90 degrees as the range: the user, endless) */
        if (b4 && b8 && !before) {
            float r = rdf(g_api->relocate_level_data(g_level, gp + (uint32_t)(int32_t)off[k]));
            if (r >= 5.0f && r <= 200.0f) g_ct_range = r;
        }
    }
    {
        char b[80];
        int m = sappend(b, 0, sizeof b, g_ct_range > 0.0f ? "Clank Shocker turret: the Kilonoid's range x100 " : "Clank Shocker turret: the Kilonoid's range not found, 25 used");
        if (g_ct_range > 0.0f) put_int(b, &m, (int)(g_ct_range * 100.0f));
        b[m] = 0, log_(b, 0);
    }
    if (g_ct_range <= 0.0f) g_ct_range = 25.0f;
}
static uint32_t ct_moby(void) { return g_ct_slot >= 0 ? moby_base() + 0x100u * (uint32_t)g_ct_slot : 0; }
static void ct_point(float* p) { int k; for (k = 0; k < 3; k++) p[k] = rdf(D->hero + 0x2010u + 4u * (uint32_t)k); }
static void ct_gone(void) {
    if (g_ct_slot >= 0 && g_api->moby_kill) g_api->moby_kill(g_mod, g_ct_slot);
    g_ct_slot = -1, g_ct_m = 0, g_ct_end = 0;
}
static void ct_spawn(void) {
    openrac_spawn_live sp;
    float p[3];
    uint32_t m, v;
    int slot;
    if (!g_spawn_live) return;
    ct_point(p);
    sp.size = sizeof sp, sp.oclass = CT_CLASS, sp.item = 41, sp.owner = -1, sp.target = -1, sp.flags = 0;
    sp.position[0] = p[0], sp.position[1] = p[1], sp.position[2] = p[2];
    sp.velocity[0] = sp.velocity[1] = sp.velocity[2] = 0.0f;
    if ((slot = g_spawn_live(g_mod, &sp)) < 0) {
        static int said;
        if (!said) said = 1, log_("Clank Shocker turret: the game made no Miniturret (its class not loaded here, the tick's cap or the level's spare slots)", 0);
        return;
    }
    g_ct_slot = slot, m = ct_moby(), g_ct_m = m;
    /* 0.0.88 (the user, 23 Dec: its shots unseen): not moby_hide, which hid its shots too (they are drawn with it);
     * its model shrunk to 5% of its size behind Clank instead */
    g_ct_scale = rdf(m + 0x2C);
    if (!(g_ct_scale > 0.0f && g_ct_scale < 100.0f)) g_ct_scale = 0.25f;
    v = rd32(m + 0x68);
    g_ct_life = in_ram(v) ? rd32(v + 0x40) : 0;
    if ((int32_t)g_ct_life <= 0 || (int32_t)g_ct_life > 100000) g_ct_life = 600; /* its idle life (miniturret_fire_shot sets it each shot): kept up */
    wr8(m + 0x20, 6); /* idle: it never aims or fires by itself */
    log_("Clank Shocker turret: Miniturret made", 0);
}
/* 0.0.91 (the user, 23 Dec: it kept firing into the distance after an enemy was dead): only a living enemy the game
 * lets be targeted, by the Miniturret's own rules (SelectBestTargetInCone, miniturret_aim_at_target): its health
 * record (pvars[0] when +0x34 & 0x20) above 0, not dying (+0x20 0xFD / 0xFE), targetable (+0x34 & 0x1000), not the
 * crates (classes 500-540); aimed at its middle (the record's +0x10 over its feet). Unlike the game's, it need not
 * have been drawn (behind Ratchet too). No such enemy within range: no shot. */
static void ct_aim(uint32_t m, float* to) {
    uint32_t info = ryno_info(m);
    float up = in_ram(info) ? rdf(info + 0x10u) : 0.5f;
    int k;
    for (k = 0; k < 3; k++) to[k] = rdf(m + 0x10u + 4u * (uint32_t)k);
    to[2] += up > 0.0f && up < 20.0f ? up : 0.5f;
}
static uint32_t ct_target(const float* from) {
    uint32_t m, end = moby_end(), best = 0;
    float bd = g_ct_range * g_ct_range, h[3], to[3];
    int k, c;
    for (k = 0; k < 3; k++) h[k] = rdf(D->hero + 0x80u + 4u * (uint32_t)k);
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        float d;
        if (!ryno_alive(m) || !(rd16(m + 0x34) & 0x1000) || ((c = rd16(m + 0xAA)) >= 500 && c < 541)) continue;
        if ((d = dist2(m, h)) >= bd) continue;
        ct_aim(m, to);
        if (level_blocked(from, to)) continue;
        bd = d, best = m;
    }
    return best;
}
/* 0.0.89 (the user, 23 Dec: its shots hit Ratchet and Clank, not the enemies): a shot's trail tests the level and
 * every moby but its own turret on its way (UpdateOwnedParticleTrails' CollLine), so from Clank's back it ran into
 * him or Ratchet first. The trail is moved out along its way, past them, once made. The 100 trails' table: the
 * address part_add_trail_entry's code builds (lui + addiu), the one holding the trail just made (owner +0x24, its
 * 120.0 timer +0x20; 0x30 each). */
static uint32_t g_ct_table, g_ct_table_fn;
static uint32_t ct_table(uint32_t fn, uint32_t turret) {
    uint32_t hi[32] = {0}, w;
    int k, i;
    if (g_ct_table && g_ct_table_fn == fn) return g_ct_table;
    for (k = 0; k < 64; k++) {
        uint32_t op, rs, rt, a;
        w = rd32(fn + 4u * (uint32_t)k), op = w >> 26, rs = (w >> 21) & 31, rt = (w >> 16) & 31;
        if (op == 0x0F) { hi[rt] = (w & 0xFFFFu) << 16; continue; }
        if (op != 0x09 || !hi[rs]) continue;
        a = hi[rs] + (uint32_t)(int32_t)(int16_t)(w & 0xFFFFu);
        if (!in_ram(a) || !in_ram(a + 100u * 0x30u)) continue;
        for (i = 0; i < 100; i++)
            if (rd32(a + 0x30u * (uint32_t)i + 0x24u) == turret && rdf(a + 0x30u * (uint32_t)i + 0x20u) == 120.0f) {
                char b[64];
                int n = sappend(b, 0, sizeof b, "Clank Shocker turret: shots' table at ");
                put_hex(b, &n, a), b[n] = 0, log_(b, 0);
                g_ct_table_fn = fn;
                return g_ct_table = a;
            }
    }
    return 0;
}
static void ct_fire(uint32_t turret, uint32_t target, const float* from) {
    typedef void (*trail_fn)(uint32_t, uint32_t);
    trail_fn f = CT_TRAIL[D - DISCS][g_level] ? (trail_fn)g_api->function_at(CT_TRAIL[D - DISCS][g_level]) : 0;
    uint32_t row = ct_mini_row(), v = rd32(turret + 0x68);
    float to[3], d[3], l, speed = rdf(row + 0x50u) / 60.0f;
    openrac_gaddr saved = 0, s;
    int k;
    if (!f || !in_ram(v)) return;
    if (!(speed > 0.01f && speed < 20.0f)) speed = 1.0f;
    ct_aim(target, to);
    for (k = 0; k < 3; k++) d[k] = to[k] - from[k];
    l = sqrtf_(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (l < 0.01f) return;
    s = g_api->stack_push(16, &saved);
    for (k = 0; k < 4; k++) wrf(s + 4u * (uint32_t)k, k < 3 ? d[k] / l * speed : 0.0f);
    f(turret, s);
    g_api->stack_pop(saved);
    { /* the trail just made: started past Ratchet and Clank (2.5 units, or half the way to a nearer enemy) */
        uint32_t t = ct_table(CT_TRAIL[D - DISCS][g_level], turret);
        float out = l * 0.5f < 2.5f ? l * 0.5f : 2.5f;
        int i;
        for (i = 0; t && i < 100; i++) {
            uint32_t e = t + 0x30u * (uint32_t)i;
            if (rd32(e + 0x24u) != turret || rdf(e + 0x20u) != 120.0f) continue;
            for (k = 0; k < 3; k++) wrf(e + 4u * (uint32_t)k, from[k] + d[k] / l * out);
        }
        if (!t) {
            static int said;
            if (!said) said = 1, log_("Clank Shocker turret: the shots' table not found (shots start at Clank)", 0);
        }
    }
    wr32(v + 0x44, 6); /* its muzzle flash, as miniturret_fire_shot */
    {
        /* 0.0.90: the game's own call, as miniturret_fire_shot makes it (moby_sound_play answered -1). 0.0.91 (the
         * user: 20% quieter): the voice it gets plays at 819 of PlayMobySound's 1024 (the voice's s16 +0x10, of
         * g_sound_state's 52 voices of 0x70 from +0x70; the sound update scales each tick's volume by it) */
        typedef int32_t (*snd_fn)(int32_t, int32_t, uint32_t);
        snd_fn snd = CT_SOUND[D - DISCS][g_level] ? (snd_fn)g_api->function_at(CT_SOUND[D - DISCS][g_level]) : 0;
        static const uint32_t VOICES[3] = {0x188660u, 0x188660u, 0x1886E0u}; /* g_sound_state */
        static int said;
        int32_t voice = snd ? snd(0, 0, turret) : -1;
        if (voice >= 0 && voice < 52) wr16(VOICES[D - DISCS] + 0x70u + 0x70u * (uint32_t)voice + 0x10u, 819);
        if (!snd && !said) said = 1, log_("Clank Shocker turret: PlayMobySound not found here", 0);
    }
}
/* Moby_PostHit: a hit from the turret deals a sixth of the Clank Shocker's damage */
static void ct_damage(uint32_t request) {
    float d = ct_shocker_damage() / 6.0f;
    static int said;
    if (!said) {
        char b[96];
        int n = sappend(b, 0, sizeof b, "Clank Shocker turret: its hits reach post_hit, each x100 ");
        said = 1, put_int(b, &n, (int)(d * 100.0f)), n = sappend(b, n, sizeof b, " before the difficulty"), b[n] = 0, log_(b, 0);
    }
    if (d > 0.0f && d < 100000.0f) wrf(request + HIT_DAMAGE, d);
}
/* 0.0.87 (the user, 23 Dec: Ratchet pulled all over the map while it fired): the turret's collision (+0x98, set from
 * its class as a Miniturret lands) stood inside Ratchet and moved with him each tick, so he was pushed and carried
 * by it as by a moving platform. Now it has none (+0x98 0), nothing it sticks to (pvars +0x70 0), and enemies don't
 * see it as a target (+0x34 0x1000 off). It is also held each tick whatever the game mode: 0.0.85-0.0.86 let it run
 * in a paused tick, where its own timers could end it (it was made again, the log's repeated "Miniturret made"). */
static void ct_hold(uint32_t m) {
    uint32_t v = rd32(m + 0x68);
    float p[3];
    int k;
    ct_point(p);
    for (k = 0; k < 3; k++) wrf(m + 0x10u + 4u * (uint32_t)k, p[k]);
    wr8(m + 0x20, 6);
    wrf(m + 0x2C, g_ct_scale * 0.05f);
    wr32(m + 0x98, 0);
    wr16(m + 0x34, (uint16_t)(rd16(m + 0x34) & ~0x1000u));
    if (in_ram(v)) {
        if (g_ct_life) wr32(v + 0x40, g_ct_life);
        wrf(v + 0x5C, 1.0f); /* its own fire held */
        wr32(v + 0x70, 0);
    }
}
static void ct_tick(void) {
    uint32_t hero = D->hero, m;
    int on, mode = (int32_t)rd32(R(D->game_mode));
    if (g_level < 0 || g_level > 30) { g_ct_level = g_level; return; }
    on = rd32(hero + 0x18D4u) != 0;
    if (g_level != g_ct_level) g_ct_level = g_level, g_ct_slot = -1, g_ct_m = 0, g_ct_left = 0, g_ct_end = 0, g_ct_was_on = on, g_ct_range = 0.0f, g_ct_paused = 0;
    if (on && g_ct_was_on && !g_ct_left && ct_on()) wr32(hero + 0x18D4u, 0), on = 0; /* on with no use of the mod's (a level loaded so): off */
    /* 0.0.91: the arenas put the switch off for a challenge of some weapons only (Maktar's 7, 8 and 13, Joba's 7 and 8:
     * their controllers keep it and put it back after; 0.0.90 fired on through those and charged the switch's return
     * as a new use): there a use is held, and goes on with what it had left, for no ammo, as the switch comes back */
    if (!on && g_ct_was_on && g_ct_left > 0 && (g_level == 2 || g_level == 11)) {
        g_ct_paused = g_ct_left, g_ct_left = 0, g_ct_end = 2 * SECOND;
        log_("Clank Shocker turret: the use held (the game put the Shocker off)", 0);
    }
    if (on && !g_ct_was_on && ct_on() && g_ct_paused > 0) {
        g_ct_left = g_ct_paused, g_ct_paused = 0, g_ct_wait = 0;
        log_("Clank Shocker turret: the held use goes on", 0);
    } else if (on && !g_ct_was_on && ct_on()) { /* a use */
        if (g_ct_range == 0.0f) ct_range();
        g_ct_left = 30 * SECOND, g_ct_wait = 0, g_ct_paused = 0;
        g_ct_ammo = (int32_t)rd32(D->ammo + 4u * CT_ITEM), g_ct_ammo_at = g_now + 2;
        log_("Clank Shocker turret: a use, 30 s", 0);
    }
    g_ct_was_on = on;
    if (g_ct_ammo_at >= 0 && g_now - g_ct_ammo_at >= 0) { /* the use's one ammo: the game's, or the mod's */
        int32_t a = (int32_t)rd32(D->ammo + 4u * CT_ITEM);
        g_ct_ammo_at = -1;
        if (a >= g_ct_ammo && a > 0) wr32(D->ammo + 4u * CT_ITEM, (uint32_t)(a - 1));
        else if (a >= g_ct_ammo) { g_ct_left = 0, g_ct_end = 1; wr32(hero + 0x18D4u, 0), on = g_ct_was_on = 0; log_("Clank Shocker turret: no ammo for a use", 0); }
    }
    m = ct_moby();
    if (m && (!live(m) || rd16(m + 0xAA) != CT_CLASS)) { /* gone by itself */
        static int said;
        if (said++ < 4) {
            char b[96];
            int n = sappend(b, 0, sizeof b, "Clank Shocker turret: gone by itself, state ");
            put_int(b, &n, in_ram(m) ? rd8(m + 0x20) : -1), n = sappend(b, n, sizeof b, " class "), put_int(b, &n, in_ram(m) ? rd16(m + 0xAA) : -1);
            b[n] = 0, log_(b, 0);
        }
        g_ct_slot = -1, g_ct_m = 0, m = 0;
    }
    if (m) ct_hold(m);
    if (g_ct_left > 0 && ct_on()) {
        float p[3];
        if (on) wr32(hero + 0x18D8u, 120); /* the game's zaps held off */
        if (mode != 0) return;
        if (--g_ct_left == 0) { wr32(hero + 0x18D4u, 0), g_ct_was_on = 0, g_ct_end = 2 * SECOND; log_("Clank Shocker turret: the use is over", 0); }
        if (!m && g_ct_left > 0 && (ct_spawn(), (m = ct_moby()) != 0)) ct_hold(m);
        if (!m) return;
        ct_point(p);
        /* Ratchet himself, Clank on his back (the game's zap asks the same) */
        if (g_ct_left > 0 && rd8(hero + 0x22B4u) == 0 && !rd16(hero + 0x24FCu) && --g_ct_wait <= 0) {
            float rate = rdf(ct_mini_row() + 0x54u), wait;
            uint32_t t = ct_target(p);
            static int said;
            if (!(rate > 0.05f && rate < 60.0f)) rate = 1.5f;
            wait = 1.0f / rate; /* 0.0.90: the Miniturret's own (0.0.89's Platinum Megaturret cut dropped) */
            if (!said) {
                char b[80];
                int n = sappend(b, 0, sizeof b, "Clank Shocker turret: a shot every x1000 s ");
                said = 1, put_int(b, &n, (int)(wait * 1000.0f)), b[n] = 0, log_(b, 0);
            }
            if (t) ct_fire(m, t, p), g_ct_wait = (int)((float)SECOND * wait + 0.5f);
            else g_ct_wait = 6;
        }
        return;
    }
    if (g_ct_left > 0 && !ct_on()) g_ct_left = 0, g_ct_end = 2 * SECOND;
    if (m) { /* the use over: its shots in flight finish, then it goes */
        uint32_t v = rd32(m + 0x68);
        if (!in_ram(v) || (int32_t)rd32(v + 0x64) <= 0 || --g_ct_end <= 0) ct_gone();
    }
}
