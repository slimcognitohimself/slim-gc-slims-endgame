/* --- the RYNO II's ricochet (0.0.67, the user's, 19 Dec) ---------------------------------------------- *
 * From Hyper on (setting ryno_ricochet): a RYNO II rocket (class 3799, homing_l00_shot_update_3,
 * L00_0040A4A8) that hits an enemy sends out one more rocket. It is the game's own RYNO II rocket
 * (moby_spawn_live, interface 1.29: its look, sound, trail, hit, damage and blast the game's), at the RYNO II
 * rocket's speed (0.0.68, the user; the game's spawn sets it: its record +0x50 a second):
 * - it bounces back the way it came, level, turned up 10-35 degrees (the Chopper blade's bounce,
 *   guided_rocket_update L00_0041CB80), and goes straight RY_STRAIGHT units;
 * - then it turns for its target on a circle of RY_TURN units at most (tighter as it nears; within 1.5 units
 *   half way at once, as the Chopper's missile_steer_toward_target L00_0041DEF0);
 * - its target: the enemy just hit, when that hit won't kill it (the Chopper's test: its health over the
 *   hit), else the nearest enemy drawn last frame within 12 units (the Chopper's pick).
 * The mod drives it through the rocket's own state (pvars: +0x10 target 0 so the game doesn't home it,
 * +0x18 speed, +0x1C yaw 0, +0x30 its heading), so the game's update still flies, hits and blows it up.
 * A rocket the mod sent out sends out one more only from Carbonox on (two in a chain), and up to three
 * at Singularity. Only the rocket's own hit counts (the hit record's flags 0x830000), once a rocket.
 * 0.0.92: that hit is caught as the enemy reads it (ryno_read), not in Moby_PostHit, which never sees it.
 * 0.0.93 (the user, 23 Dec: they flew off into the sky and went nowhere): 0.0.67-0.0.92 bounced straight back (up
 * a diving rocket's way), flew the Chopper's 10 ticks' way and turned by the Chopper's spring (built up over 30
 * ticks): at the RYNO II rocket's speed a loop tens of units wide (a host sim at 1 unit a tick: 11% back on their
 * target within 10 s, 26 units out). Now level, 1.5 units straight, a 2-unit circle: back in 7-17 ticks, within 6.5
 * units, at 0.75-2 units a tick. */
#define RY_STRAIGHT 1.5f /* units straight after the bounce */
#define RY_TURN 2.0f     /* the turning circle's radius, units */
#define RY_RAMP 2        /* ticks for the turn to build up */
#define RY_ITEM 44
#define RY_ROCKET 3799
#define RY_MAX 32
#define RY_FLAGS 0x830000u
typedef int (*spawn_live_fn)(openrac_mod*, const openrac_spawn_live*);
static spawn_live_fn g_spawn_live;
static int g_ryno_on;
static float hit_divisor(uint32_t victim);
typedef struct { uint32_t m, target, from; int gen, quiet, ramp, age, gone; float speed, dir[3]; } ryno_child;
static ryno_child g_rc[RY_MAX];
typedef struct { uint32_t victim; int gen; float at[3], dir[3]; } ryno_due;
static ryno_due g_rdue[RY_MAX];
static int g_rdue_n;
static uint32_t g_rsent[RY_MAX]; /* rockets that have sent theirs, this tick and the last */
static int g_rsent_at[RY_MAX];

static int ryno_depth(void) { /* rockets in a chain after the player's own */
    int t = g_tier[RY_ITEM];
    return !g_ryno_on || !tiered(RY_ITEM) ? 0 : t >= 15 ? 3 : t >= 5 ? 2 : 1;
}
static float rfabs(float x) { return x < 0.0f ? -x : x; }
static float racos(float x) { /* Abramowitz-Stegun 4.4.45, within 7e-5 */
    float a = rfabs(x), r;
    if (a > 1.0f) a = 1.0f;
    r = sqrtf_(1.0f - a) * (1.5707288f + a * (-0.2121144f + a * (0.0742610f - 0.0187293f * a)));
    return x < 0.0f ? 3.14159265f - r : r;
}
static void rsincos(float x, float* s, float* c) { /* |x| up to pi */
    float x2 = x * x;
    *s = x * (1.0f - x2 / 6.0f * (1.0f - x2 / 20.0f * (1.0f - x2 / 42.0f * (1.0f - x2 / 72.0f))));
    *c = 1.0f - x2 / 2.0f * (1.0f - x2 / 12.0f * (1.0f - x2 / 30.0f * (1.0f - x2 / 56.0f * (1.0f - x2 / 90.0f))));
}
static int rnorm(float* v) {
    float l = sqrtf_(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (!(l > 0.0001f)) return 0;
    v[0] /= l, v[1] /= l, v[2] /= l;
    return 1;
}
/* v turned by `a` toward the unit vector w (in their plane) */
static void rturn(float* v, const float* w, float a) {
    float d = v[0] * w[0] + v[1] * w[1] + v[2] * w[2], p[3], s, c;
    p[0] = w[0] - v[0] * d, p[1] = w[1] - v[1] * d, p[2] = w[2] - v[2] * d;
    if (!rnorm(p)) { /* w along v: nothing to turn, or straight behind it: round by the side (0.0.93) */
        if (d > 0.0f) return;
        p[0] = -v[1], p[1] = v[0], p[2] = 0.0f;
        if (!rnorm(p)) p[0] = 1.0f, p[1] = 0.0f, p[2] = 0.0f;
    }
    rsincos(a, &s, &c);
    v[0] = v[0] * c + p[0] * s, v[1] = v[1] * c + p[1] * s, v[2] = v[2] * c + p[2] * s;
    rnorm(v);
}
static uint32_t ryno_info(uint32_t m) { /* its health record (pvars[0] when +0x34 & 0x20), 0 for none */
    uint32_t pv, info;
    if (!in_ram(m) || !(rd16(m + 0x34) & 0x20) || !in_ram(pv = rd32(m + 0x68))) return 0;
    return in_ram(info = rd32(pv)) ? info : 0; /* 0.0.91: read only inside game memory; the Zodiac and the Shocker turret use it too */
}
static int ryno_alive(uint32_t m) {
    uint32_t info;
    int st;
    if (!m || !in_ram(m) || !enemy(m)) return 0;
    st = rd8(m + 0x20);
    return st != 0xFE && st != 0xFD && (info = ryno_info(m)) != 0 && rdf(info) > 0.0f;
}
/* the Chopper's pick: the nearest enemy drawn last frame within 12 units of `p`, but `skip` */
static uint32_t ryno_pick(const float* p, uint32_t skip) {
    uint32_t m, end = moby_end(), best = 0, info;
    float bd = 12.0f * 12.0f, dx, dy, dz, d2;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        int c;
        if (m == skip || !rd8(m + 0x31) || !ryno_alive(m)) continue;
        c = rd16(m + 0xAA);
        if (c >= 500 && c < 541) continue;
        info = ryno_info(m);
        dx = rdf(m + 0x10) - p[0], dy = rdf(m + 0x14) - p[1], dz = rdf(m + 0x18) + rdf(info + 0x10u) - p[2];
        d2 = dx * dx + dy * dy + dz * dz;
        if (d2 < bd) bd = d2, best = m;
    }
    return best;
}
static int ryno_child_of(uint32_t m) { /* a rocket the mod sent out: a live one first, else one gone in the last ticks */
    int i;
    for (i = 0; i < RY_MAX; i++) if (g_rc[i].m == m && !g_rc[i].gone) return i;
    for (i = 0; i < RY_MAX; i++) if (g_rc[i].m == m) return i;
    return -1;
}
/* Where a rocket hit: the hit point its CollLine wrote in the ring record (+0x00, world units), else the rocket's own
 * place (its update puts it at the hit point before it goes), else the enemy's middle back along the way it came; each
 * taken only within 20 units of the enemy (a record from Moby_PostHit has no point; a rocket's moby may be reused). */
static void ryno_at(uint32_t victim, uint32_t hit, uint32_t src, float* at) {
    uint32_t from[2];
    int j, k;
    from[0] = hit, from[1] = src + 0x10u;
    for (j = 0; j < 2; j++) {
        for (k = 0; k < 3; k++) at[k] = rdf(from[j] + 4u * (uint32_t)k);
        if ((j == 0 || rd16(src + 0xAA) == RY_ROCKET) && (at[0] != 0.0f || at[1] != 0.0f) && dist2(victim, at) < 400.0f) return;
    }
    for (k = 0; k < 3; k++) at[k] = rdf(victim + 0x10u + 4u * (uint32_t)k) - 1.5f * rdf(hit + 0x10u + 4u * (uint32_t)k);
    at[2] += 0.5f;
}
/* 0.0.92 (the user, 23 Dec: no ricochet at Hyper): a rocket's own hit, as the enemy reads it (Moby_GetHitMessage). Its
 * CollLine, given the rocket's hit record, writes the hit into the queue itself (func_002761F8 / func_00277F48's ring
 * record: +0x00 the hit point, +0x10 the record's direction, +0x20 the rocket, +0x24 its flags 0x830000, +0x2C the damage) and never calls
 * Moby_PostHit, where 0.0.67-0.0.91 waited for it: only its blast is posted (0x810000, the 0.0.73 and 0.0.91 logs), so
 * no rocket was ever sent out. A hit read again (the same ring record) counts once. */
static uint32_t g_ry_src[64], g_ry_dir[64];
static void ryno_read(uint32_t victim, uint32_t hit) {
    uint32_t src = rd32(hit + 0x20u), flags = rd32(hit + 0x24u);
    int k = (int)((hit >> 6) & 63u), i, gen = 0, free = -1;
    if (!in_ram(src) || rd16(src + 0xAA) != RY_ROCKET || !enemy(victim)) return;
    if (g_ry_src[k] == src && g_ry_dir[k] == rd32(hit + 0x10u)) return; /* this hit, read again */
    g_ry_src[k] = src, g_ry_dir[k] = rd32(hit + 0x10u);
    {
        static int said;
        if (said < 3) {
            char b[64];
            int q = sappend(b, 0, sizeof b, "RYNO II rocket hit read: flags ");
            said++, put_int(b, &q, (int)(flags >> 16)), q = sappend(b, q, sizeof b, " <<16"), b[q] = 0;
            log_(b, 0);
        }
    }
    if ((flags & RY_FLAGS) != RY_FLAGS || !ryno_depth() || g_rdue_n >= RY_MAX) return;
    if ((i = ryno_child_of(src)) >= 0) gen = g_rc[i].gen;
    if (gen >= ryno_depth()) return;
    for (i = 0; i < RY_MAX; i++) {
        if (g_rsent[i] == src && g_now - g_rsent_at[i] <= 1) return; /* this rocket has sent its one */
        if (free < 0 && (!g_rsent[i] || g_now - g_rsent_at[i] > 1)) free = i;
    }
    if (free >= 0) g_rsent[free] = src, g_rsent_at[free] = g_now;
    g_rdue[g_rdue_n].victim = victim, g_rdue[g_rdue_n].gen = gen + 1;
    ryno_at(victim, hit, src, g_rdue[g_rdue_n].at);
    for (k = 0; k < 3; k++) g_rdue[g_rdue_n].dir[k] = rdf(hit + 0x10u + 4u * (uint32_t)k);
    g_rdue_n++;
}
static float row_speed(int item, float fallback) { /* a weapon's shot speed (record +0x50 a second), a tick */
    float s = rdf(row_of(item) + 0x50u);
    return (s > 0.0f && s < 10000.0f ? s : fallback) / (float)SECOND;
}
/* After the tick: the rockets due sent out (from the mod's tick, as moby_spawn_live asks). */
static void ryno_send(void) {
    int k, i;
    for (k = 0; k < g_rdue_n; k++) {
        ryno_due* d = &g_rdue[k];
        openrac_spawn_live sp;
        float r[3], up[3] = {0.0f, 0.0f, 1.0f}, a, sp_tick = row_speed(RY_ITEM, 60.0f), q;
        uint32_t info, target = 0, m, pv;
        int slot;
        r[0] = -d->dir[0], r[1] = -d->dir[1], r[2] = 0.0f; /* 0.0.93: back the way it came, level (not up a dive's way) */
        if (!rnorm(r)) r[0] = 1.0f, r[1] = 0.0f, r[2] = 0.0f;
        g_rand = g_rand * 1664525u + 1013904223u + (uint32_t)g_now;
        a = (10.0f + 25.0f * (float)((g_rand >> 16) % 1000u) / 1000.0f) * 0.017453293f;
        if (rfabs(r[2]) < 0.98f) rturn(r, up, a); /* back off it, and up */
        /* its target: the enemy hit, if that hit leaves it standing (the Chopper's test), else the next */
        if (ryno_alive(d->victim) && (info = ryno_info(d->victim)) != 0 &&
            rdf(info) > rdf(row_of(RY_ITEM) + 0x70u) / hit_divisor(d->victim)) target = d->victim;
        else target = ryno_pick(d->at, d->victim);
        for (i = 0; i < RY_MAX && g_rc[i].m; i++) {}
        if (i == RY_MAX || !g_spawn_live) continue;
        sp.size = sizeof sp, sp.oclass = RY_ROCKET, sp.item = RY_ITEM, sp.owner = -1, sp.target = -1, sp.flags = 0;
        sp.position[0] = d->at[0] + r[0] * 1.5f, sp.position[1] = d->at[1] + r[1] * 1.5f, sp.position[2] = d->at[2] + r[2] * 1.5f;
        sp.velocity[0] = r[0] * sp_tick, sp.velocity[1] = r[1] * sp_tick, sp.velocity[2] = r[2] * sp_tick;
        if ((slot = g_spawn_live(g_mod, &sp)) < 0) {
            static int said;
            if (!said) said = 1, log_("RYNO II ricochet: the game made no rocket (the tick's cap or the level's spare slots)", 0);
            continue;
        }
        m = moby_base() + 0x100u * (uint32_t)slot;
        g_rc[i].m = m, g_rc[i].target = target, g_rc[i].from = d->victim, g_rc[i].gen = d->gen;
        g_rc[i].speed = (pv = rd32(m + 0x68)) != 0 && rdf(pv + 0x18u) > 0.0f && rdf(pv + 0x18u) < 50.0f ? rdf(pv + 0x18u) : sp_tick;
        q = RY_STRAIGHT / g_rc[i].speed + 0.999f; /* 0.0.93: 1.5 units straight (was the Chopper's 10 ticks' way) */
        g_rc[i].quiet = q < 1.0f ? 1 : q > 8.0f ? 8 : (int)q;
        g_rc[i].ramp = 0, g_rc[i].age = 0, g_rc[i].gone = 0;
        {
            static int said;
            if (said < 3) {
                char b[64];
                int q = sappend(b, 0, sizeof b, "RYNO II ricochet: a rocket sent out, chain step ");
                said++, put_int(b, &q, d->gen), q = sappend(b, q, sizeof b, ", speed x100 ");
                put_int(b, &q, (int)(g_rc[i].speed * 100.0f)), b[q] = 0, log_(b, 0);
            }
        }
        g_rc[i].dir[0] = r[0], g_rc[i].dir[1] = r[1], g_rc[i].dir[2] = r[2];
    }
    g_rdue_n = 0;
}
/* Each tick: each rocket the mod sent out, steered for its target. */
static void ryno_tick(void) {
    int i;
    if ((int32_t)rd32(R(D->game_mode)) != 0) return;
    ryno_send();
    for (i = 0; i < RY_MAX; i++) {
        ryno_child* c = &g_rc[i];
        uint32_t pv, info;
        float p[3], t[3], w[3], dist, ang, reach, step;
        if (!c->m) continue;
        /* 0.0.92: a rocket gone is kept 5 ticks, so the hit its enemy reads a tick later is still known as a sent one's */
        if (c->gone && ++c->gone > 5) c->m = 0, c->gone = 0;
        if (c->gone || !c->m) continue;
        if (!in_ram(c->m) || rd16(c->m + 0xAA) != RY_ROCKET || rd8(c->m + 0x20) >= 0x80 || !(pv = rd32(c->m + 0x68)) || ++c->age > 600) {
            c->gone = 1;
            continue;
        }
        p[0] = rdf(c->m + 0x10), p[1] = rdf(c->m + 0x14), p[2] = rdf(c->m + 0x18);
        if (c->quiet > 0) c->quiet--; /* straight after the bounce, RY_STRAIGHT units */
        else {
            if (!ryno_alive(c->target)) c->target = ryno_pick(p, c->from), c->ramp = 0;
            if (c->target && (info = ryno_info(c->target)) != 0) {
                t[0] = rdf(c->target + 0x10), t[1] = rdf(c->target + 0x14), t[2] = rdf(c->target + 0x18) + rdf(info + 0x10u);
                w[0] = t[0] - p[0], w[1] = t[1] - p[1], w[2] = t[2] - p[2];
                dist = sqrtf_(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
                if (rnorm(w)) {
                    if (dist < 1.5f) { /* close: half way round at once */
                        c->dir[0] += w[0], c->dir[1] += w[1], c->dir[2] += w[2];
                        if (!rnorm(c->dir)) c->dir[0] = w[0], c->dir[1] = w[1], c->dir[2] = w[2];
                    } else { /* 0.0.93: round a circle of RY_TURN, tighter as it nears (half the way left), at most */
                        if (c->ramp < RY_RAMP) c->ramp++;
                        ang = racos(c->dir[0] * w[0] + c->dir[1] * w[1] + c->dir[2] * w[2]);
                        reach = dist * 0.5f;
                        if (reach > RY_TURN) reach = RY_TURN;
                        if (reach < 0.4f) reach = 0.4f;
                        step = c->speed / reach * (float)c->ramp / (float)RY_RAMP;
                        rturn(c->dir, w, step < ang ? step : ang);
                    }
                }
            }
        }
        wr32(pv + 0x10u, 0);                     /* no target: the game flies it along +0x30 */
        wr8(pv + 0x26u, 0);
        wrf(pv + 0x18u, c->speed);
        wrf(pv + 0x1Cu, 0.0f), wrf(pv + 0x20u, 0.0f);
        wrf(pv + 0x30u, c->dir[0]), wrf(pv + 0x34u, c->dir[1]), wrf(pv + 0x38u, c->dir[2]), wrf(pv + 0x3Cu, 0.0f);
    }
}
/* on_shot_end: a rocket the mod sent out is gone (its slot free for the game's next). */
static void ryno_end(int slot) {
    int i;
    uint32_t m;
    if (slot < 0) return;
    m = moby_base() + 0x100u * (uint32_t)slot;
    for (i = 0; i < RY_MAX; i++) if (g_rc[i].m == m && !g_rc[i].gone) g_rc[i].gone = 1; /* 0.0.92: kept a few ticks (ryno_tick) */
}
