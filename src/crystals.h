/* Crystal-fed enemies (0.0.46, the user's request, 14 Dec). In Hardcore Mode only:
 *
 *  - Tabora (level 8): a Desert Dune Monster (class 0x1002) within 30 units of a Desert Crystal Shell
 *    (class 0x96A, the breakable with a crystal inside);
 *  - Grelbin (level 19): an Arctic Leviathan (class 0xF57) within 50 units of a moonstone breakable
 *    (its update is UpdateBreakablePickupSpawner, L19 0x4203F0 / v2.00 0x421720 / PAL 0x425AE0, which
 *    drops the moonstone, class 4710; found by that update, as the class is not named);
 *
 * gets a tendril of electricity from the crystal, in the crystal's colour, with no damage (0.0.95, the
 * user: three times as thick), and chimes as its crystals do (0.0.95, cr_hum). For each crystal feeding it the enemy takes 20% less damage again (x 0.8 a crystal) and deals
 * 20% more (+20% a crystal; 0.0.47, 10% before). Once the crystal is broken the tendril and its share go.
 *
 * The tendril: the game's own untextured line particles (PARTICLES.md: render kind 2, one pixel, colour
 * 1 at +0x04 for end 1 at +0x10, colour 2 at +0x0C for end 2 at +0x20, byte 3 the blend), made each
 * tick from the hero's update with the game's allocator (part_alloc) as type 0x3B, whose update only
 * counts its timer (+0x0A, 2: drawn once) down: a jagged path of segments, made again each tick so it
 * flickers as an arc does. 0.0.95: OpenRAC draws such a line one PS2 pixel wide (z / 406.35 world units at depth z,
 * across the line and the view ray from the camera to its middle: world.cpp line_particle), so each segment is drawn
 * three times, the two others one pixel to either side: three pixels wide. */

#define CR_LINES 8      /* segments in a tendril */
#define CR_MAX 128      /* crystals kept track of */
#define CR_ENEMIES 64   /* fed enemies */
#define CR_DRAWN 16     /* tendrils drawn a tick (0.0.95: 24 before; three lines a segment now: 384 particles at most) */
#define CR_SEE 150.0f   /* drawn within this of Ratchet */
static const uint32_t PART_ALLOC[3] = {0x2B9030u, 0x2B9BE8u, 0x2B9F50u};
static const uint32_t MOON_UPDATE[3] = {0x4203F0u, 0x421720u, 0x425AE0u};
/* 0.0.47: the creatures themselves, by their own update (functions.tsv by hash; PAL from names_local):
 * the armor pieces a Dune Monster sheds kept its class and drew tendrils of their own (the user). */
static const uint32_t DUNE_UPDATE[3] = {0x426730u, 0x427D98u, 0x42BE14u};      /* dune_monster_update */
static const uint32_t LEVIATHAN_UPDATE[3] = {0x4160A0u, 0x4173C0u, 0x41B440u}; /* leviathan_update */
/* 0.0.47: tendrils only once the creature is roused by Ratchet (the user). The Leviathan: its AI mode
 * (+0x95, moby_set_state's sub-state) 2, or its vars +0x2FC 1, which is what puts it in mode 2
 * (leviathan_update case 0; its mode 1 is a wander on a timer, not Ratchet). The Dune Monster's update
 * is not decompiled: its state (+0x20) first changing from what it was when first seen, Ratchet within
 * 60 units. Kept for the creature's life in the level (a latch by slot, cleared when the slot is
 * another moby). */
#define CR_SLOTS 2048
static uint8_t g_cr_first[CR_SLOTS], g_cr_awake[CR_SLOTS];
static uint16_t g_cr_who[CR_SLOTS]; /* the class +1 the latch is for */
static int g_cr_latch_level = -2, g_cr_woke_said = -2;

static uint32_t g_cr_enemy[CR_ENEMIES];
static uint8_t g_cr_count[CR_ENEMIES];
static int g_cr_enemies, g_cr_said = -2;

/* The crystals feeding `m` (0: none): read by the damage both ways. */
static int crystals_feeding(uint32_t m) {
    int k;
    for (k = 0; k < g_cr_enemies; k++) if (g_cr_enemy[k] == m) return g_cr_count[k];
    return 0;
}
static int g_cr_took_said = -2, g_cr_dealt_said = -2;
static float crystal_taken(uint32_t m) { /* the share of a hit it still takes: 0.8 a crystal */
    int n = SE_UP(SED_CRYSTALS) ? crystals_feeding(m) : 0, c = n; /* 1.1.1: none while stood down (api.h) */
    float f = 1.0f;
    while (n-- > 0) f *= 0.8f; /* 0.0.47: 20% a crystal (was 10%) */
    if (c && g_cr_took_said != g_level) { /* once a level: the buff seen at work */
        char b[96];
        int k = sappend(b, 0, sizeof b, "crystal-fed enemy hit: takes x");
        put_int(b, &k, (int)(f * 1000.0f + 0.5f)), k = sappend(b, k, sizeof b, "/1000, crystals ");
        put_int(b, &k, c), b[k] = 0, log_(b, 0), g_cr_took_said = g_level;
    }
    return f;
}
static float crystal_dealt(uint32_t m) {
    int n = SE_UP(SED_CRYSTALS) ? crystals_feeding(m) : 0;
    if (n && g_cr_dealt_said != g_level) {
        char b[96];
        int k = sappend(b, 0, sizeof b, "crystal-fed enemy hit Ratchet: deals +");
        put_int(b, &k, 20 * n), k = sappend(b, k, sizeof b, "%"), b[k] = 0, log_(b, 0), g_cr_dealt_said = g_level;
    }
    return 1.0f + 0.2f * (float)n; /* 0.0.47: +20% a crystal (was 10%) */
}

static int crystal_whole(uint32_t m) { /* standing and not broken */
    return live(m) && rd8(m + 0x20) != 2 && !(rd16(m + 0x34) & 1u);
}

/* One segment of a tendril: a line particle from a to b. */
static void cr_line(uint32_t (*alloc)(int32_t), const float* a, const float* b, uint32_t rgba) {
    uint32_t r = alloc(0x3B);
    int j;
    if (!in_ram(r)) return;
    wr8(r + 1, 2);            /* render kind 2: an untextured line */
    wr8(r + 3, 0x44);         /* the lines' blend */
    wr32(r + 4, rgba);        /* colour 1 */
    wr16(r + 0xA, 2);         /* the timer: drawn once */
    wr32(r + 0xC, rgba);      /* colour 2 */
    for (j = 0; j < 3; j++) wrf(r + 0x10 + 4u * (uint32_t)j, a[j]), wrf(r + 0x20 + 4u * (uint32_t)j, b[j]);
    wrf(r + 0x1C, 1.0f), wrf(r + 0x2C, 1.0f);
    wr32(r + 0x30, 0);        /* not kept beside the hero (its update's mode) */
}
static uint32_t g_cr_rand = 0x9E3779B9u;
static float cr_rand(void) { /* -1 to 1 */
    g_cr_rand = g_cr_rand * 1664525u + 1013904223u;
    return (float)((g_cr_rand >> 9) & 0xFFFF) / 32767.5f - 1.0f;
}
static float sqrtf_(float x);
static float g_cr_eye[3], g_cr_fwd[3];
static int g_cr_cam; /* the camera read this tick (camera_view) */
static void cr_tendril(uint32_t (*alloc)(int32_t), const float* from, const float* to, uint32_t rgb) {
    float p[CR_LINES + 1][3], d[3];
    int i, j;
    for (j = 0; j < 3; j++) d[j] = to[j] - from[j];
    for (i = 0; i <= CR_LINES; i++) {
        float t = (float)i / CR_LINES, w = (i == 0 || i == CR_LINES) ? 0.0f : 0.35f;
        for (j = 0; j < 3; j++) p[i][j] = from[j] + d[j] * t + w * cr_rand();
    }
    for (i = 0; i < CR_LINES; i++) {
        const float *a = p[i], *b = p[i + 1];
        float e[3], m[3], n[3], l, za, zb, a2[3], b2[3];
        cr_line(alloc, a, b, 0x80000000u | rgb);
        if (!g_cr_cam) continue;
        for (j = 0; j < 3; j++) e[j] = b[j] - a[j], m[j] = 0.5f * (a[j] + b[j]) - g_cr_eye[j];
        n[0] = e[1] * m[2] - e[2] * m[1], n[1] = e[2] * m[0] - e[0] * m[2], n[2] = e[0] * m[1] - e[1] * m[0];
        l = sqrtf_(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        za = (a[0] - g_cr_eye[0]) * g_cr_fwd[0] + (a[1] - g_cr_eye[1]) * g_cr_fwd[1] + (a[2] - g_cr_eye[2]) * g_cr_fwd[2];
        zb = (b[0] - g_cr_eye[0]) * g_cr_fwd[0] + (b[1] - g_cr_eye[1]) * g_cr_fwd[1] + (b[2] - g_cr_eye[2]) * g_cr_fwd[2];
        if (!(l > 1e-6f) || za <= 0.0f || zb <= 0.0f) continue;
        za /= 406.35f * l, zb /= 406.35f * l; /* a pixel at each end, along the unit normal */
        for (j = 0; j < 3; j++) a2[j] = a[j] + n[j] * za, b2[j] = b[j] + n[j] * zb;
        cr_line(alloc, a2, b2, 0x80000000u | rgb);
        for (j = 0; j < 3; j++) a2[j] = a[j] - n[j] * za, b2[j] = b[j] - n[j] * zb;
        cr_line(alloc, a2, b2, 0x80000000u | rgb);
    }
}

/* 0.0.95 (the user, 23 Dec: "a faint hum matching the sound of the crystals ... a chime effect before they're
 * collected ... at 20% of its normal volume"): a fed enemy within CR_HUM_NEAR of Ratchet (the CR_HUMS nearest) chimes
 * as its crystal does when hit (crystal_shell_update_damage, UpdateBreakablePickupSpawner: its class's sounds 0-2 at
 * random), one chime after another, from the enemy, at a fifth of the sound's volume: snd_play_from_class_bank
 * (func_002E5DA0, each level's copy: the crystal's class's bank, played from the enemy) gives the voice, whose volume
 * (s16 +0x80 of its 0x70 row in g_sound_state, 0x400 as it starts) the sound update applies each tick. */
#define CR_HUMS 4
#define CR_HUM_NEAR 40.0f
#define CR_HUM_VOLUME 205 /* 20% of 0x400 */
static const uint32_t CR_SND[3][2] = {{0x36D988u, 0x35D480u}, {0x36EBE0u, 0x35E4A8u}, {0x370098u, 0x35F880u}}; /* Tabora, Grelbin */
static const uint32_t CR_VOICES[3] = {0x188660u, 0x188660u, 0x1886E0u}; /* g_sound_state */
static uint32_t g_hum_moby[CR_HUMS];
static int g_hum_voice[CR_HUMS] = {-1, -1, -1, -1}, g_hum_level = -2;
typedef struct { uint32_t m; int cls; float d2; } cr_cand;
static void cr_hum(const cr_cand* c, int nc, int tabora) {
    typedef int32_t (*snd_fn)(int32_t, int32_t, uint32_t, int32_t);
    snd_fn snd = (snd_fn)g_api->function_at(CR_SND[D - DISCS][tabora ? 0 : 1]);
    int i, j;
    if (g_hum_level != g_level) {
        for (i = 0; i < CR_HUMS; i++) g_hum_moby[i] = 0, g_hum_voice[i] = -1;
        g_hum_level = g_level;
    }
    for (i = 0; i < CR_HUMS; i++) { /* a slot whose enemy is no longer near and fed lets its chime end */
        for (j = 0; j < nc && c[j].m != g_hum_moby[i]; j++) {}
        if (j == nc) g_hum_moby[i] = 0, g_hum_voice[i] = -1;
    }
    for (j = 0; j < nc; j++) {
        uint32_t row;
        int v;
        for (i = 0; i < CR_HUMS && g_hum_moby[i] != c[j].m; i++) {}
        if (i == CR_HUMS) { /* a new one: a free slot */
            for (i = 0; i < CR_HUMS && g_hum_moby[i]; i++) {}
            if (i == CR_HUMS) break;
            g_hum_moby[i] = c[j].m, g_hum_voice[i] = -1;
        }
        v = g_hum_voice[i];
        row = CR_VOICES[D - DISCS] + 0x70u * (uint32_t)(v < 0 ? 0 : v);
        if (v >= 0 && rd8(row + 0x74) && rd32(row + 0x88) == c[j].m) continue; /* still chiming */
        if (!snd) continue;
        v = snd((int32_t)((cr_rand() + 1.0f) * 1.4999f), 0, c[j].m, c[j].cls);
        g_hum_voice[i] = v >= 0 && v < 52 ? v : -1;
        if (g_hum_voice[i] >= 0) wr16(CR_VOICES[D - DISCS] + 0x70u * (uint32_t)v + 0x80u, CR_HUM_VOLUME);
    }
}

/* Each tick from the hero's update: who is fed, and their tendrils. */
static void crystals_tick(void) {
    static uint32_t cr[CR_MAX];
    uint32_t m, end, hero, moon = MOON_UPDATE[D - DISCS];
    int ncr = 0, k, drawn = 0, cls_enemy, tabora;
    float range2, hx, hy, hz;
    uint32_t (*alloc)(int32_t);
    if (!SE_UP(SED_CRYSTALS)) return; /* 1.1.1: stood down by another mod (api.h) */
    cr_cand hum[CR_HUMS];
    int nhum = 0;
    g_cr_enemies = 0;
    tabora = g_level == 8;
    if (g_mode != 2 || (!tabora && g_level != 19) || (int32_t)rd32(R(D->game_mode)) != 0) return;
    cls_enemy = tabora ? 0x1002 : 0xF57;
    range2 = tabora ? 30.0f * 30.0f : 50.0f * 50.0f;
    for (m = moby_base(), end = moby_end(); m && m <= end && ncr < CR_MAX; m += 0x100)
        if (crystal_whole(m) && (tabora ? rd16(m + 0xAA) == 0x96A : rd32(m + 0x64) == moon)) cr[ncr++] = m;
    if (g_cr_said != g_level) {
        char b[120];
        int n = sappend(b, 0, sizeof b, tabora ? "Desert Crystals feeding Dune Monsters: " : "Moonstones feeding Arctic Leviathans: ");
        put_int(b, &n, ncr), n = sappend(b, n, sizeof b, " crystals standing");
        b[n] = 0, log_(b, 0), g_cr_said = g_level;
    }
    if (!ncr) return;
    hero = hero_moby();
    hx = rdf(hero + 0x10), hy = rdf(hero + 0x14), hz = rdf(hero + 0x18);
    alloc = (uint32_t(*)(int32_t))g_api->function_at(PART_ALLOC[D - DISCS]);
    { /* 0.0.95: the camera, for the tendrils' width (1.12) */
        openrac_camera cam;
        for (k = 0; k < (int)sizeof cam; k++) ((uint8_t*)&cam)[k] = 0;
        cam.size = sizeof cam;
        g_cr_cam = g_api->api_minor >= 12 && g_api->size >= offsetof(openrac_api, camera_view) + sizeof(void*) && g_api->camera_view &&
                   g_api->camera_view(&cam) == OPENRAC_HOOK_OK;
        for (k = 0; k < 3; k++) g_cr_eye[k] = cam.eye[k], g_cr_fwd[k] = cam.forward[k];
    }
    if (g_cr_latch_level != g_level) {
        for (k = 0; k < CR_SLOTS; k++) g_cr_who[k] = 0;
        g_cr_latch_level = g_level;
    }
    for (m = moby_base(), end = moby_end(); m && m <= end && g_cr_enemies < CR_ENEMIES; m += 0x100) {
        float ex, ey, ez, near;
        int n = 0, slot = (int)((m - moby_base()) >> 8), awake;
        if (rd16(m + 0xAA) != cls_enemy || !live(m)) continue;
        if (rd32(m + 0x64) != (tabora ? DUNE_UPDATE : LEVIATHAN_UPDATE)[D - DISCS]) continue; /* a shed piece */
        ex = rdf(m + 0x10), ey = rdf(m + 0x14), ez = rdf(m + 0x18);
        if (slot < 0 || slot >= CR_SLOTS) continue;
        if (g_cr_who[slot] != (uint16_t)(cls_enemy + 1)) /* a new creature in this slot */
            g_cr_who[slot] = (uint16_t)(cls_enemy + 1), g_cr_first[slot] = rd8(m + 0x20), g_cr_awake[slot] = 0;
        if (!g_cr_awake[slot]) {
            float dx = ex - hx, dy = ey - hy, dz = ez - hz;
            if (tabora ? rd8(m + 0x20) != g_cr_first[slot] && dx * dx + dy * dy + dz * dz <= 60.0f * 60.0f
                       : rd8(m + 0x95) == 2 || rd32(rd32(m + 0x68) + 0x2FC) == 1)
                g_cr_awake[slot] = 1;
            if (g_cr_awake[slot] && g_cr_woke_said != g_level) {
                char b[100];
                int q = sappend(b, 0, sizeof b, tabora ? "Dune Monster roused: state " : "Arctic Leviathan roused: mode ");
                put_int(b, &q, tabora ? g_cr_first[slot] : rd8(m + 0x95));
                if (tabora) q = sappend(b, q, sizeof b, " to "), put_int(b, &q, rd8(m + 0x20));
                b[q] = 0, log_(b, 0), g_cr_woke_said = g_level;
            }
        }
        awake = g_cr_awake[slot];
        if (!awake) continue; /* the buff too waits for it: the tendrils show it */
        for (k = 0; k < g_cr_enemies; k++) { /* one creature, one set: a second of its class within 4 units is its own piece */
            uint32_t o = g_cr_enemy[k];
            float dx = rdf(o + 0x10) - ex, dy = rdf(o + 0x14) - ey, dz = rdf(o + 0x18) - ez;
            if (dx * dx + dy * dy + dz * dz < 16.0f) break;
        }
        if (k < g_cr_enemies) continue;
        near = (ex - hx) * (ex - hx) + (ey - hy) * (ey - hy) + (ez - hz) * (ez - hz) <= CR_SEE * CR_SEE;
        for (k = 0; k < ncr; k++) {
            float cx = rdf(cr[k] + 0x10), cy = rdf(cr[k] + 0x14), cz = rdf(cr[k] + 0x18);
            float dx = cx - ex, dy = cy - ey, dz = cz - ez;
            if (dx * dx + dy * dy + dz * dz > range2) continue;
            if (!n++) { /* 0.0.95: the nearest fed enemies chime (cr_hum), with their first crystal's sounds */
                float d2 = (ex - hx) * (ex - hx) + (ey - hy) * (ey - hy) + (ez - hz) * (ez - hz);
                int q = d2 > CR_HUM_NEAR * CR_HUM_NEAR ? -1 : nhum < CR_HUMS ? nhum++ : d2 < hum[CR_HUMS - 1].d2 ? CR_HUMS - 1 : -1;
                if (q >= 0) {
                    hum[q].m = m, hum[q].cls = (int16_t)rd16(cr[k] + 0xAA), hum[q].d2 = d2;
                    for (; q > 0 && hum[q].d2 < hum[q - 1].d2; q--) { cr_cand t = hum[q]; hum[q] = hum[q - 1], hum[q - 1] = t; }
                }
            }
            if (near && alloc && drawn < CR_DRAWN) {
                float a[3] = {cx, cy, cz + 0.6f}, b[3] = {ex, ey, ez + (tabora ? 2.0f : 4.0f)};
                /* the crystal's colour (its texture's): Tabora's purple, Grelbin's moonstone blue; 0x80 = 1 */
                cr_tendril(alloc, a, b, tabora ? 0x00702A60u : 0x00804C2Au);
                drawn++;
            }
        }
        if (n) g_cr_enemy[g_cr_enemies] = m, g_cr_count[g_cr_enemies++] = (uint8_t)(n > 255 ? 255 : n);
    }
    cr_hum(hum, nhum, tabora);
}
