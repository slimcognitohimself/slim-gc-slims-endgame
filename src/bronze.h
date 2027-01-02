/* Slim's Endgame: Bronze Bolts (included by slims_endgame.c after endgame.h).
 *
 * The user's rule (13 Dec): in Hardcore from Challenge Mode 1, in Casual from Challenge Mode 2, each
 * bolt coin one of the listed enemies drops is Bronze at 50% (100% for the Arctic Leviathan, the
 * Desert Dune Monster, Notak's Thug Ships and the Megacorp Hover Tanks). A Bronze coin is drawn
 * bronze, flies to Ratchet 20% slower, plays the bolt sound 25% lower, and pays its value times
 * (Ratchet's bolt multiplier + 3) in all. Setting `bronze_bolts`.
 *
 * How (SDK's own recipe for a mod's coin, rac2.h): around Moby_RecordDeath of a listed enemy the
 * coins Bolt_SpawnPickup makes are marked; Bolt_Collect adds the rest with openrac_api.bolts. The
 * coin's pull step (its vars +0x64, raised by the game toward 0.533 a frame, UpdateBoltPickupMoby)
 * is held at 80% each tick. The sound: the coin plays entry 0 of its class's sound list right after
 * Bolt_Collect (PlayMobySound(0, 32, coin)), whose pitch bend is picked from that entry's min/max
 * (+0x10/+0x14, AllocateSoundVoice); for a Bronze coin they are lowered by 637 (-4.98 semitones,
 * x0.75: the game's underwater bend -0x5F4 is an octave at 128 a semitone) and put back after. */

/* 0.0.47: 25% (was 50%, the Thug Ship 100%); the Dune Monster, the Hover Tanks and the Leviathan 100% (the user, 14 Dec) */
/* 0.0.48 (the user, 14 Dec): Oozla, Maktar and Barlow dropped; Boldan/Aranos 15, Snivelak 75, Smolg/Damosel 40 */
static const struct { int8_t level; int16_t cls; int8_t percent; } BRONZE_OF[] = {
    {3, 4092, 25},              /* Endako: Megacorp Rivet Bot */
    {6, 3015, 25},              /* Notak: Thug Ship */
    {8, 4098, 100},             /* Tabora: Desert Dune Monster */
    {9, 3260, 100},             /* Dobbo: Megacorp Hover Tank */
    {11, 3335, 25},             /* Joba: Jobian Saur-Beast */
    {12, 3007, 25},             /* Todano: Megacorp Robot Guard */
    {13, 3748, 15},             /* Boldan: the bigger Thug (picked at random of 3747/3748; to confirm) */
    {14, 4396, 15},             /* Aranos Prison: the flame bot (to confirm) */
    {16, 3771, 75}, {16, 3893, 75}, /* Snivelak: the tank and the hovercraft */
    {17, 3007, 40},             /* Smolg: Megacorp Robot Guard */
    {18, 3850, 40},             /* Damosel: Extermibot (its legs give the bolts) */
    {19, 3927, 100},            /* Grelbin: Arctic Leviathan */
    {20, 3260, 100},            /* Yeedil: Megacorp Hover Tank */
};
/* 0.0.53 (the user, 15 Dec): from Challenge Mode 2 on, Bronze Bolts come from the three sources 0.0.48
 * took off the list (at their 0.0.47 rate, 25%), and the list above gives Cobalt Bolts instead. */
static const struct { int8_t level; int16_t cls; int8_t percent; } BRONZE_LATE[] = {
    {1, 2466, 25},              /* Oozla: Mutant Swamp Beast */
    {2, 2501, 25},              /* Maktar: the Thug the dropship brings */
    {4, 2234, 25},              /* Barlow: the Saur-Beast's kin */
};
/* 0.0.54 (the user, 15 Dec): Cobalt only, from Challenge Mode 2: Yeedil's Megacorp Troopers at 15% (the legs,
 * class 3343, are the placed moby: 110 on Yeedil; the torso 3342 is their part). */
#define COBALT_EXTRA_LEVEL 20
#define COBALT_EXTRA_CLASS 3343
#define COBALT_EXTRA_PERCENT 15
/* Cobalt Bolts (0.0.53, the user): Bronze Bolts' rules, model, glow and sounds, in HTML #354855, pulled in
 * at half a Bronze Bolt's speed (a quarter of the game's), worth 2,000 x (multiplier + 5) in Casual and
 * 2,000 x the multiplier in Hardcore; from Challenge Mode 2 on, from the list above. */
/* 0.0.64 (the user, 17 Dec: far too dark, gold still showing): drawn PLATINUM (its texture desaturated and brightened,
 * a stronger shine) times a lighter cobalt, on the coin's model without its chrome (the gold came from the coin's
 * own "_metal" chrome mesh, which the paint never reached); 0.0.53-0.0.63: PAINT 0x354855 over the chrome model */
#define COBALT_RGB 0x5B8EDCu
#define COBALT_HALO 0x2A4C6Eu  /* 0xBBGGRR taken away: more red and green than blue, leaving the ground blue-grey */
#define COBALT_GLOW 0x6FA0E6u  /* the glow's hue, 0xRRGGBB: cobalt, lighter (0.0.53-0.0.63 0x5A7EA8) */
#define COBALT_PULL 0.13333333f
#define COBALT_VALUE 2000
#define BRONZE_RGB 0xBE5F48u /* 0.0.42: a few shades lighter again (the user, 14 Dec: still hard to tell from the
                             * other bolts); 0.0.41 0xA8503C, after his edited Gold Bolt picture; 0.0.39-0.0.40
                             * 0xB4643C, 0.0.38 0xA0522D, 0.0.36-0.0.37 0x4B3D31 */
/* 0.0.45: the coin's glow puff (type 0x3B) darkens instead of adding light (the user, 14 Dec: on sand any
 * added light reads white; a darker shade wanted). OpenRAC draws a particle with its byte 3 as the GS
 * ALPHA register's low byte (world.cpp: "byte 3 is the blend"; the renderer takes any of the chip's
 * blends, subtraction too: direct.cpp blend_equation). The game's 0x48 is Cs x As + Cd (added light);
 * 0x42 is Cd - Cs x As: the same soft shape, taken away from what is behind it instead. Taking away
 * more green and blue than red leaves the sand a dark red-brown where the glow was (sand ~(225, 210,
 * 160) to ~(150, 80, 50) at the middle with the game's alpha 0x60), and a dark ground darker still.
 * Not see-through blending (Cs - Cd) x As + Cd: that would draw the sprite's whole square if its
 * texture is opaque where it is black. */
#define BLEND_DARKEN 0x42u
#define BRONZE_HALO 0x4A5732u /* 0xBBGGRR taken away, the chip's units (0x80 = 1): R 0x32 G 0x57 B 0x4A */
#define BRONZE_GLOW 0xFF5A32u /* 0.0.43: the glow's hue, stronger red-brown (the user: at a distance it read white or
                              * gold, its colour faint); 0.0.41-0.0.42 0xE6695A */
#define BRONZE_GLOW_LIGHT 115u /* its light: 115% of the game's own glow's luminance (0.0.41-0.0.42: 80%) */
#define BRONZE_PULL 0.26666667f /* half the game's pull (0.5333 a frame, UpdateBoltPickupMoby) */
#define BRONZE_MAX 128 /* 0.0.64: 64 before the CM4 drops on every bolt source */
#define BRONZE_VALUE 1300 /* 0.0.53 (the user, 15 Dec): 1,300 x (multiplier + 3) in Casual, 1,300 x the multiplier in Hardcore; 2,000 x (multiplier + 3) before */
#define COIN_FIRST 0x0D      /* OPENRAC_RAC2_BOLT_CLASS: 1, 5, 20, 50, 100, 500, 1000 */
static const int COIN_VALUE[7] = {1, 5, 20, 50, 100, 500, 1000};

static uint32_t g_bronze[BRONZE_MAX];
static uint8_t g_bkind[BRONZE_MAX]; /* 1 Bronze, 2 Cobalt */
#define KIND_RGB(k) ((k) == 2 ? COBALT_RGB : BRONZE_RGB)
#define KIND_MAT(k) ((k) == 2 ? 2u /* PLATINUM */ : 5u /* PAINT, no rim */)
static int cobalt_model(void);
static openrac_rac2_Bolt_SpawnPickup g_coin_original;
static openrac_rac2_Bolt_Collect g_collect_original;

static int is_coin(uint32_t m) {
    int c;
    return in_ram(m) && (c = rd16(m + 0xAA)) >= COIN_FIRST && c < COIN_FIRST + 7;
}
/* 0.0.53 (the user, 15 Dec): both difficulties from Challenge Mode 1. CM1: Bronze from BRONZE_OF. CM2 on:
 * Bronze from BRONZE_LATE, Cobalt from BRONZE_OF. The debug settings: Bronze Bolts Everywhere plays CM1's
 * rule on any run, Cobalt Bolts Everywhere CM2's (both: CM2's). */
static int g_coin_kind;
static int list_percent(int late, uint32_t moby) {
    int k, c = rd16(moby + 0xAA), n = late ? (int)(sizeof BRONZE_LATE / sizeof BRONZE_LATE[0]) : (int)(sizeof BRONZE_OF / sizeof BRONZE_OF[0]);
    for (k = 0; k < n; k++) {
        int lv = late ? BRONZE_LATE[k].level : BRONZE_OF[k].level, cl = late ? BRONZE_LATE[k].cls : BRONZE_OF[k].cls;
        if (cl == c && lv == g_level) return late ? BRONZE_LATE[k].percent : BRONZE_OF[k].percent;
    }
    return 0;
}
static int bronze_percent(uint32_t moby) { /* sets g_coin_kind (1 Bronze, 2 Cobalt) for the percent it gives */
    int run = cycle(), p;
    g_coin_kind = 0;
    if (!in_ram(moby)) return 0;
    if (!g_bronze_on) return 0;
    if (run < 1) return 0;
    if (run == 1) return (p = list_percent(0, moby)) ? (g_coin_kind = 1, p) : 0;
    if (run >= 4) { /* 0.0.64: the Cobalt sources drop only Cobalt; every other source is coin_spawn's (BLANKET) */
        if (g_cobalt_on && (list_percent(0, moby) ||
            (g_level == COBALT_EXTRA_LEVEL && rd16(moby + 0xAA) == COBALT_EXTRA_CLASS)))
            return g_coin_kind = 2, 100;
        return 0;
    }
    if ((p = list_percent(1, moby))) return g_coin_kind = 1, p;
    if (g_cobalt_on && (p = list_percent(0, moby))) return g_coin_kind = 2, p;
    if (g_cobalt_on && g_level == COBALT_EXTRA_LEVEL && rd16(moby + 0xAA) == COBALT_EXTRA_CLASS) return g_coin_kind = 2, COBALT_EXTRA_PERCENT;
    return 0;
}
static int bronze_find(uint32_t m) {
    int k;
    for (k = 0; k < BRONZE_MAX; k++) if (g_bronze[k] == m) return k;
    return -1;
}
static int bronze_slot(uint32_t m) { return (int)((m - moby_base()) >> 8); }
static void bronze_look(uint32_t m, int on, int kind) {
    /* the body: the coin's model with the bronze texture; the paint (1.34) gives its glow the bronze
     * colour at the game's own glow's brightness (TINT where the port has no paint) */
    if (g_material && g_material(g_mod, m, on ? KIND_MAT(kind) : MATERIAL_NONE, on ? KIND_RGB(kind) : 0) != 0 && on)
        g_material(g_mod, m, 1u /* TINT */, KIND_RGB(kind));
    if (g_api->api_minor >= 33 && g_api->size >= offsetof(openrac_api, moby_model_slot) + sizeof(void*) && g_api->moby_model_slot) {
        openrac_moby_model mm;
        /* the coins' class scales (OpenRAC's level manifests, every level): the 1000 coin's size on each */
        static const float SCALE[7] = {0.009893163f, 0.011514141f, 0.011514141f, 0.017172327f, 0.016090142f, 0.020720491f, 0.016763289f};
        int j, model = on ? (kind == 2 ? cobalt_model() : bronze_model()) : -1, c = rd16(m + 0xAA) - COIN_FIRST;
        float r = c >= 0 && c < 7 ? SCALE[6] / SCALE[c] : 1.0f;
        if (on && model < 0) return;
        for (j = 0; j < (int)sizeof mm; j++) ((uint8_t*)&mm)[j] = 0;
        mm.size = sizeof mm, mm.model = model;
        mm.matrix[0] = mm.matrix[5] = mm.matrix[10] = r, mm.matrix[15] = 1.0f;
        g_api->moby_model_slot(g_mod, bronze_slot(m), &mm);
    }
}
static void bronze_drop(int k) {
    if (in_ram(g_bronze[k])) bronze_look(g_bronze[k], 0, 0);
    g_bronze[k] = 0, g_bkind[k] = 0;
}
/* 0.0.64 (the user, 17 Dec): from Challenge Mode 4 every other bolt source (enemies, crates and the rest) drops
 * Bronze at 25% a coin; from Challenge Mode 5 Cobalt too, 25% more (one roll: under 25 Cobalt, 25 to 49 Bronze). The
 * Cobalt sources (bronze_percent) are left out: theirs are all Cobalt. 0 for a plain coin. */
static int blanket_kind(void) {
    int run = cycle(), r;
    if (run < 4) return 0;
    g_rand = g_rand * 1664525u + 1013904223u + (uint32_t)g_now;
    r = (int)((g_rand >> 16) % 100u);
    if (run >= 5 && g_cobalt_on && r < 25) return 2;
    if (g_bronze_on && r >= 25 && r < 50) return 1;
    return 0;
}
static uint32_t coin_spawn(uint32_t source, uint32_t position, uint32_t velocity, uint32_t flags,
                           int32_t value, int32_t counted) {
    uint32_t m = g_coin_original(source, position, velocity, flags, value, counted);
    int k, kind = 0;
    if (!m) return m;
    if ((k = bronze_find(m)) >= 0) bronze_drop(k); /* a new coin where an old one was */
    if (!is_coin(m)) return m;
    if (g_bronze_percent) kind = chance(g_bronze_percent) ? (g_coin_kind ? g_coin_kind : 1) : 0;
    else kind = blanket_kind();
    if (kind && (k = bronze_find(0)) >= 0) {
        g_bronze[k] = m, g_bkind[k] = (uint8_t)kind;
        bronze_look(m, 1, g_bkind[k]);
    }
    return m;
}
/* A Bronze Bolt's own pickup sound (assets/bronze_chime.wav). The game's own for the coin (its class's
 * sound 0, PlayMobySound(0, 32, coin) right after the collect) is refused for that one play: its
 * definition's loop byte (+0x18) set, which a one-shot play must match (AllocateSoundVoice), and put
 * back the next tick. Without the file the game's sound plays. */
static uint32_t g_pitch_def;
static uint8_t g_pitch_loop;
static int g_chime = -2, g_chimes[3], g_chime_n;
static void pitch_back(void) {
    if (g_pitch_def) wr8(g_pitch_def + 0x18, g_pitch_loop);
    g_pitch_def = 0;
}
/* The Bronze Bolts' own pickup sounds: one of three at random a pickup, as the game picks one of its
 * own three for a bolt (assets/bronze_chime.wav, bronze_chime2.wav, bronze_chime3.wav). */
static int chime(void) {
    static const char* const F[3] = {"assets/bronze_chime.wav", "assets/bronze_chime2.wav", "assets/bronze_chime3.wav"};
    int k;
    if (g_chime == -2) {
        g_chime = -1, g_chime_n = 0;
        for (k = 0; k < 3; k++) {
            int id = g_api->api_minor >= 12 && g_api->sound_load ? g_api->sound_load(g_mod, F[k]) : -1;
            if (id >= 0) g_chimes[g_chime_n++] = id;
        }
        if (!g_chime_n) log_("Bronze Bolts: no sounds in assets, the game's own sound plays", 0);
    }
    if (!g_chime_n) return -1;
    g_rand = g_rand * 1664525u + 1013904223u + (uint32_t)g_now;
    g_chime = g_chimes[(g_rand >> 16) % (uint32_t)g_chime_n];
    return g_chime;
}
static void coin_collect(uint32_t m) {
    int k = bronze_find(m);
    pitch_back();
    if (k >= 0 && is_coin(m)) {
        uint32_t cls = rd32(m + 0x24), def = in_ram(cls) ? rd32(cls + 40) : 0;
        int value = COIN_VALUE[rd16(m + 0xAA) - COIN_FIRST], mult = rd8(R(D->progress) + 0x3Au);
        if (mult < 1) mult = 1;
        g_collect_original(m);
        { /* the game paid the coin's own value; Casual: base x (multiplier + 3 / + 5), Hardcore: base x multiplier */
            int cob = g_bkind[k] == 2, base = cob ? COBALT_VALUE : BRONZE_VALUE;
            { /* 1.1.1: the pay in all through other mods' filters (api.h) */
                int32_t all = base * (g_mode == 2 ? mult : mult + (cob ? 5 : 3));
                if (se_filtered(SE_FILTER_BOLT_PAY)) all = se_i32(se_filter(SE_FILTER_BOLT_PAY, cob ? 2u : 1u, value, (double)all));
                if (all != value) g_api->bolts(all - value); /* less than the coin's own takes the rest back */
            }
        }
        if (chime() >= 0 && in_ram(def) && rd8(cls + 13) > 0) {
            g_pitch_def = def, g_pitch_loop = rd8(def + 0x18), wr8(def + 0x18, 1);
            g_api->sound_play(g_mod, g_chime, 1.0f, 1.0f, 0);
        }
        bronze_drop(k);
        return;
    }
    if (k >= 0) bronze_drop(k);
    g_collect_original(m);
}
/* 0.0.37: the coin's glow in its own colour (the user: it kept the bolts' own). The coin's update
 * (UpdateBoltPickupMoby) spawns its glow each tick (part_spawn_trail_puff: a fading puff at the coin's
 * position, every other tick a spark within 0.05 of it), colours from the game's globals shared by every
 * coin. Run from the hero's update (after the mobys' updates, before the picture): each particle (the
 * pool, 0x40 a record, byte 1 bit 7 a free one: OpenRAC's render.c) within 0.06 of a Bronze coin gets
 * the bronze hue at its own brightness (its colour word +4, 0xAABBGGRR), once (a mark in byte 1 bit 6
 * would be the game's, so the colour itself says it: already bronze, left). */
static const uint32_t PART_POOL[3] = {0x1B1D90u, 0x1B1D10u, 0x1B1D90u}; /* the pool's pointer, +8 the highest slot */
static int g_bronze_near[8], g_bronze_near_n;
static uint32_t g_bronze_was[64];
/* g_puff_gate_ok (slims_endgame.c): the moby gate is ours: the puff's size is doubled as it is made */
static int g_bronze_glowed, g_bronze_kinds[8], g_bronze_kinds_n, g_bronze_glow_said = -2, g_bronze_glow_ticks;
static void bronze_glow_log(void) { /* once a level, 2 s after the first Bronze coin: what the glow recolour found */
    char b[200];
    int m, j;
    if (g_bronze_glow_said == g_level || ++g_bronze_glow_ticks < 120) return;
    g_bronze_glow_said = g_level, g_bronze_glow_ticks = 0;
    m = sappend(b, 0, sizeof b, "Bronze glow: ");
    put_int(b, &m, g_bronze_glowed), m = sappend(b, m, sizeof b, " particles recoloured near the coins, types");
    for (j = 0; j < g_bronze_kinds_n; j++) m = sappend(b, m, sizeof b, " "), put_hex(b, &m, (uint32_t)g_bronze_kinds[j]);
    m = sappend(b, m, sizeof b, " (colours first seen");
    for (j = 0; j < g_bronze_kinds_n; j++) m = sappend(b, m, sizeof b, " "), put_hex(b, &m, g_bronze_was[g_bronze_kinds[j] & 0x3F]);
    m = sappend(b, m, sizeof b, "); within a unit, left:");
    for (j = 0; j < g_bronze_near_n; j++) m = sappend(b, m, sizeof b, " "), put_hex(b, &m, (uint32_t)g_bronze_near[j]);
    b[m] = 0, log_(b, 0);
    g_bronze_glowed = 0, g_bronze_kinds_n = 0, g_bronze_near_n = 0;
}
static void bronze_glow(void) {
    uint32_t pool, at = R(PART_POOL[D - DISCS]);
    int highest, i, k, n = 0;
    float pos[BRONZE_MAX][3];
    int kind[BRONZE_MAX];
    for (k = 0; k < BRONZE_MAX; k++)
        if (g_bronze[k] && is_coin(g_bronze[k]))
            pos[n][0] = rdf(g_bronze[k] + 0x10), pos[n][1] = rdf(g_bronze[k] + 0x14), pos[n][2] = rdf(g_bronze[k] + 0x18), kind[n++] = g_bkind[k];
    if (!n || !in_ram(at) || !in_ram(pool = rd32(at))) return;
    bronze_glow_log();
    highest = (int32_t)rd32(at + 8);
    for (i = 0; i <= highest && i < 2048; i++) {
        uint32_t r = pool + 0x40u * (uint32_t)i, c, nr, ng, nb;
        float x, y, z;
        if (rd8(r + 1) & 0x80) continue;
        x = rdf(r + 0x10), y = rdf(r + 0x14), z = rdf(r + 0x18);
        for (k = 0; k < n; k++) {
            float dx = x - pos[k][0], dy = y - pos[k][1], dz = z - pos[k][2], d = dx * dx + dy * dy + dz * dz;
            if (d <= 0.0036f) break;
            if (d <= 1.0f && g_bronze_near_n < 8) { /* within a unit, not recoloured: for the log */
                int t = rd8(r), j;
                for (j = 0; j < g_bronze_near_n && g_bronze_near[j] != t; j++) {}
                if (j == g_bronze_near_n) g_bronze_near[g_bronze_near_n++] = t;
            }
        }
        if (k == n) continue;
        c = rd32(r + 4);
        {
            uint32_t halo = kind[k] == 2 ? COBALT_HALO : BRONZE_HALO, glow = kind[k] == 2 ? COBALT_GLOW : BRONZE_GLOW;
        if (rd8(r) == 0x3B) { /* the glow puff: darkening, the halo's colour (its alpha the game's) */
            if (g_bronze_was[0x3B] == 0) g_bronze_was[0x3B] = (c & 0xFFFFFF00u) | rd8(r + 3) | 1u << 31; /* its blend byte, for the log */
            if (rd8(r + 3) == BLEND_DARKEN && (c & 0xFFFFFFu) == halo) continue;
            if (rd8(r + 3) != BLEND_DARKEN && !g_puff_gate_ok) wrf(r + 0xC, rdf(r + 0xC) * 2.0f); /* twice the size, once */
            wr8(r + 3, BLEND_DARKEN), wr32(r + 4, (c & 0xFF000000u) | halo);
            g_bronze_glowed++;
            if (g_bronze_kinds_n < 8) {
                int j;
                for (j = 0; j < g_bronze_kinds_n && g_bronze_kinds[j] != 0x3B; j++) {}
                if (j == g_bronze_kinds_n) g_bronze_kinds[g_bronze_kinds_n++] = 0x3B;
            }
            continue;
        }
        { /* 0.0.40: the glow's light kept, not its brightest channel (the user: the glow could hardly be seen,
           * a dull brown added to the picture is little light). The bolts' own colour, lighter, scaled to
           * the game's glow's luminance (0.30 R + 0.59 G + 0.11 B), each channel at most 0xFF. */
            uint32_t cr = c & 0xFF, cg = (c >> 8) & 0xFF, cb = (c >> 16) & 0xFF;
            uint32_t lum = 30u * cr + 59u * cg + 11u * cb, hl;
            nr = (glow >> 16) & 0xFF, ng = (glow >> 8) & 0xFF, nb = glow & 0xFF;
            if (g_bronze_was[rd8(r) & 0x3F] == 0) g_bronze_was[rd8(r) & 0x3F] = c | 1u; /* the first seen, for the log */
            hl = 30u * nr + 59u * ng + 11u * nb;
            { /* already ours (the glow's hue): left, so 80% isn't taken again each tick */
                int32_t e1 = (int32_t)(cg * nr) - (int32_t)(cr * ng), e2 = (int32_t)(cb * nr) - (int32_t)(cr * nb);
                int32_t tol = (int32_t)(cr * nr / 12u) + 2 * (int32_t)nr;
                if (cr && e1 <= tol && e1 >= -tol && e2 <= tol && e2 >= -tol) continue;
            }
            lum = lum * BRONZE_GLOW_LIGHT / 100u;
            nr = nr * lum / hl, ng = ng * lum / hl, nb = nb * lum / hl;
            { /* the hue kept at the top: the largest channel at most 0xFF */
                uint32_t mx2 = nr > ng ? (nr > nb ? nr : nb) : (ng > nb ? ng : nb);
                if (mx2 > 0xFF) nr = nr * 0xFF / mx2, ng = ng * 0xFF / mx2, nb = nb * 0xFF / mx2;
            }
        }
        if ((c & 0xFFFFFFu) != (nb << 16 | ng << 8 | nr)) g_bronze_glowed++;
        if (g_bronze_kinds_n < 8) { /* what was found near the coins, for the log */
            int t = rd8(r), j;
            for (j = 0; j < g_bronze_kinds_n && g_bronze_kinds[j] != t; j++) {}
            if (j == g_bronze_kinds_n) g_bronze_kinds[g_bronze_kinds_n++] = t;
        }
        wr32(r + 4, (c & 0xFF000000u) | nb << 16 | ng << 8 | nr);
        /* 0.0.42: the glow twice as wide (the user). The puff (type 0x3B, part_spawn_fading) keeps its size in
         * its +0xC float (size x 210000; its +0xA is its 2-tick timer); done here, once: a puff already in the
         * glow's hue is passed by above. */
        }
    }
}
/* 0.0.44: the glow made bronze as the coin makes it (the user: "perhaps the original bolt glow is still
 * there too?"). It was: the coin's puff lives two ticks and the coins are updated after the hero's
 * update, so each puff was drawn once in the bolts' gold before bronze_glow above caught it. Now the
 * game's gate around each moby's update (on_moby_update, 1.9): before a Bronze coin's update the two
 * globals its puff takes (part_spawn_trail_puff: g_trail_puff_effect_id the colour, g_trail_puff_lifetime
 * really its size) are the glow's colour and twice the size; after it, the game's again. Every other coin
 * keeps the game's. bronze_glow stays for any puff made outside the gate (its hue check leaves these). */
static const uint32_t PUFF_COLOUR[3] = {0x1AE900u, 0x1AE8B8u, 0x1AE970u}; /* RAC2_ADDR of D_001AE900 */
static const uint32_t PUFF_SIZE[3] = {0x1AE8F0u, 0x1AE8A8u, 0x1AE960u};   /* D_001AE8F0, 0x10 before it */
static uint32_t g_puff_c_at, g_puff_s_at, g_puff_c, g_puff_s;
static int g_puff_swapped, g_puff_gated, g_puff_said = -2;
/* 1.0.17 (the user): the white flashes over the whole screen, each its own setting, on by default. Both are drawn by a
 * draw callback the gun's update registers, from its pvars, after the tick's updates:
 * - Blitz Cannon (class 2801, UpdateSpreadWeapon; RenderRadialRingAndQuad draws the near quad and the screen-wide
 *   rectangle while pvars s32 +0x28 flash_frames is not 0, nothing else reads it): set to 0. Class 1489 (blitz_gun_update,
 *   beam_draw_ring_and_core: the same while s32 +0x40 ticks is not 0, nothing else reads it): set to 0.
 * - Zodiac (class 3784, charging_weapon_update): in state 5 it registers gfx_draw_screen_flash_fade (four screen-wide
 *   rectangles added in grey 128 - 2 x pvars s32 +8, which is also the state's timer): the timer is kept and set to 64
 *   (grey 0: adds nothing) until the gun's next update, before which it is put back.
 * 1.0.20: the gun in hand is not run by the moby loop (the moby gate, 1.0.17-1.0.19, never saw it: no line in the user's
 * 29 Dec log) but by the hero's update (UpdateHeroHeldObject, from UpdateHeroAimAndTransitions, in Hero_Update): so
 * around Hero_Update (approach_speed): flash_pre before it, flash_post after it. */
static uint32_t g_fl_gun, g_fl_pv, g_fl_timer;
static int g_fl_held, g_fl_level = -9, g_fl_said;
static int fl_class(uint32_t m) { uint16_t c = rd16(m + 0xAAu); return c == 2801 || c == 1489 || c == 3784 ? c : 0; }
static void flash_pre(void) { /* the Zodiac's timer back before its update */
    if (g_fl_level != g_level) g_fl_level = g_level, g_fl_held = 0, g_fl_gun = 0, g_fl_said = 0; /* a new level */
    if (g_fl_held && rd16(g_fl_gun + 0xAAu) == 3784 && rd32(g_fl_gun + 0x68u) == g_fl_pv) wr32(g_fl_pv + 8u, g_fl_timer);
    g_fl_held = 0;
}
static void flash_post(void) {
    int32_t item = (int32_t)rd32(D->hero + 0x1248u);
    uint32_t m, end, pv;
    int c;
    if (item != 26 && item != 43) return; /* Blitz Gun / Cannon, Zodiac in hand */
    if (!(g_fl_gun && live(g_fl_gun) && (c = fl_class(g_fl_gun)) != 0 && (item == 43) == (c == 3784))) {
        g_fl_gun = 0, end = moby_end();
        for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
            if (live(m) && (c = fl_class(m)) != 0 && (item == 43) == (c == 3784)) { g_fl_gun = m; break; }
        if (!g_fl_gun) return;
    }
    c = fl_class(g_fl_gun), pv = rd32(g_fl_gun + 0x68u);
    if (!in_ram(pv)) return;
    if (c != 3784 && S.blitz_flash) {
        uint32_t at = pv + (c == 2801 ? 0x28u : 0x40u);
        if (rd32(at) && !(g_fl_said & 1)) g_fl_said |= 1, log_(c == 2801 ? "Blitz flash held back (class 2801)" : "Blitz flash held back (class 1489)", 0);
        wr32(at, 0);
    } else if (c == 3784 && S.zodiac_flash && rd8(g_fl_gun + 0x20u) == 5) {
        if (!(g_fl_said & 2)) g_fl_said |= 2, log_("Zodiac flash held back (state 5)", 0);
        g_fl_timer = rd32(pv + 8u), g_fl_pv = pv, g_fl_held = 1;
        wr32(pv + 8u, 64u); /* grey 128 - 2 x 64 = 0 when the flash is drawn; its own value back before the next update */
    }
}
/* 1.0.25 (the user): the HK22 Gun's flash, its own setting, on by default. Each of its missiles (class 0xD01,
 * UpdateHomingProjectile, which the Seeker Gun fires too) hits through seeker_apply_projectile_hit, whose
 * SpawnExplosion(position, 0.75, shake 1, puffs 0, 1, 0, sparks 20, trails 45, orient 1, shockwave 0, extra 1, flags 0)
 * makes an explosion moby (class 0x13A0, follow_target_update). Each of its updates registers flash_draw_and_sprite in
 * the overlay draw list, which adds grey 128 over the whole screen (gfx_draw_colored_rectangle, GS_BLEND_ADD) on its
 * first frame or two while pvars s32 +0x1C (extra, the draw's "flash") is not 0 (no other SpawnExplosion call has
 * puffs 0, 1, 0; the counts stay as made).
 * 1.0.27 (the user): the Vaporizer's the same way. Each hit of the Pulse Rifle's last version (its row's level set)
 * is ApplyAreaHitOrEmitParticles's SpawnExplosion(position, 1.0, shake 1, puffs 40, 20, 30, sparks 40, trails 50,
 * orient 1, shockwave 1, extra 1, flags 0): the Hoverbomb's and a Yeedil scene's have the same counts at size 1.5.
 * 1.0.27 (the user): the Nanotech upgrade's flash. A rise of the most Nanotech (hero_update_collection_progress) spawns
 * the lightning burst (effect_controller_spawn: class 0xCE7, hero_lightning_burst_update): sparks round Ratchet for
 * 60 ticks (state 2, pvars s32 +4 the timer), then its push on enemies near him and 120 ticks of glow (state 3, 4).
 * Each update registers gfx_update_screen_fade in the overlay draw list: white over the whole screen in state 2 at
 * alpha 128 x (1 - timer / 60)^2, otherwise while the timer is 106 or more at 128 x ease(timer - 105 / 15) (PAL: 50;
 * 88, 87, 12).
 * 1.1.1 (the user, 2 Jan: the Mini-Nuke flashes too): its blast (class 3078, mini_nuke_blast_update) registers
 * mini_nuke_blast_draw each update, which draws its rings, then (blast_draw_screen_flash) white over the whole screen
 * at alpha pvars s32 +0x24 (111, then 5 less each tick), then its shell and ripple. That alpha is in the rings' colour
 * too, so it is left alone: the draw is called with the screen's width (g_screen_adjust_offsets.display_width, s16
 * +0x150) at 0 for the moment, so the white is an empty rectangle and the rest is drawn as the game draws it.
 * 1.1.1 (the user, 1 and 2 Jan: they all still flashed; 1.0.25 and 1.0.27 worked from the moby gate, whose calls never
 * showed in any log): the draws are wrapped through the game's own list (g_overlay_draw_callback_count 0x1B160C, its
 * functions 0x1BA040, their arguments 0x1BA140 on v1.01; v2.00 0x80 lower; PAL as v1.01), which RenderFrame runs after
 * the mobys. From the hero's update a pair (Item_VersionColor, SF_KEY) goes first in the list; when the game calls it,
 * the mod (version_color) points each of these draws' pairs at Item_VersionColor too and keeps the game's function.
 * When the game reaches one, the mod holds its flash back for the moment (the burst's timer where its white is 0: 60, or
 * 105, PAL 50, 87; the explosion's flag 0; the blast's width 0), calls the game's draw and puts it back at once. */
static const uint32_t NB_LIST[3][3] = {{0x1B160Cu, 0x1BA040u, 0x1BA140u}, {0x1B158Cu, 0x1B9FC0u, 0x1BA0C0u},
                                       {0x1B160Cu, 0x1BA040u, 0x1BA140u}};
static const uint32_t SF_WIDTH[3] = {0x1A65D0u, 0x1A65D0u, 0x1A6650u}; /* g_screen_adjust_offsets (0x1A6480; PAL 0x1A6500) + 0x150 */
#define SF_KEY 0x5E5E5E5Fu /* the mod's own pair's argument: no item, no address */
static uint32_t g_nb_moby; /* the burst */
static struct { uint32_t moby, fn; int kind; } g_sf[24]; /* this frame's draws sent through the mod */
static int g_sf_n, g_sf_said[5] = {-9, -9, -9, -9, -9};
typedef void (*sf_draw_fn)(uint32_t);
static int sf_kind(uint32_t m) { /* 1 Nanotech, 2 HK22, 3 Vaporizer, 4 Mini-Nuke; 0: the game's alone */
    uint32_t b = moby_base(), pv, c;
    if (m < b || m >= moby_end() || ((m - b) & 0xFFu) || !in_ram(pv = rd32(m + 0x68u))) return 0;
    c = rd16(m + 0xAAu);
    if (c == 0xCE7u) return m == g_nb_moby && S.nano_flash;
    if (c == 0xC06u) return S.nuke_flash ? 4 : 0;
    if (c != 0x13A0u || !rd32(pv + 0x1Cu)) return 0;
    if (S.hk22_flash && rd32(pv + 0x20u) == 0 && rd32(pv + 0x24u) == 1 && rd32(pv + 0x28u) == 0 && rd32(pv + 0x2Cu) == 20 &&
        rd32(pv + 0x30u) == 45 && rd32(pv + 0x34u) == 0) return 2;
    if (S.vaporizer_flash && rd32(pv + 0x20u) == 40 && rd32(pv + 0x24u) == 20 && rd32(pv + 0x28u) == 30 &&
        rd32(pv + 0x2Cu) == 40 && rd32(pv + 0x30u) == 50 && rd32(pv + 0x34u) == 1 && rd32(pv + 0x14u) == 0x3F800000u) return 3;
    return 0;
}
static int sf_call(uint32_t a) {
    static const char* const SAID[5] = {"", "Nanotech upgrade flash held back", "HK22 flash held back (its missile's explosion)",
                                        "Vaporizer flash held back (its hit's explosion)", "Mini-Nuke flash held back (its blast)"};
    const int pal = (int)(D - DISCS) == 2;
    uint32_t count = R(NB_LIST[D - DISCS][0]), fns = R(NB_LIST[D - DISCS][1]), args = R(NB_LIST[D - DISCS][2]);
    uint32_t tramp = ol_tramp(), w = R(SF_WIDTH[D - DISCS]), at = 0, was = 0, put = 0, pv, n, i, m, f;
    int k, kind;
    sf_draw_fn draw;
    if (a == SF_KEY) { /* ours, first in the list */
        g_sf_n = 0;
        if (!tramp || !in_ram(count)) return 1;
        for (n = rd32(count), i = 1; i < n && i < 64u && g_sf_n < 24; i++)
            if ((f = rd32(fns + 4u * i)) != tramp && (kind = sf_kind(m = rd32(args + 4u * i))) != 0)
                g_sf[g_sf_n].moby = m, g_sf[g_sf_n].fn = f, g_sf[g_sf_n++].kind = kind, wr32(fns + 4u * i, tramp);
        return 1;
    }
    for (k = 0; k < g_sf_n && (!a || g_sf[k].moby != a); k++) {}
    if (k == g_sf_n) return 0;
    kind = g_sf[k].kind, f = g_sf[k].fn, g_sf[k].moby = 0; /* a second pair of the same moby takes the next */
    pv = rd32(a + 0x68u);
    if (kind == 1) {
        at = pv + 4u, was = rd32(at), put = was;
        if (rd8(a + 0x20) == 2) put = pal ? 50u : 60u;
        else if ((int32_t)was >= (pal ? 88 : 106)) put = pal ? 87u : 105u;
    } else if (kind < 4) at = pv + 0x1Cu, was = rd32(at), put = 0;
    else if (rd32(pv + 0x24u) && in_ram(w)) at = w, was = rd16(w), put = 0;
    if (at && put != was) {
        if (kind == 4) wr16(at, 0); else wr32(at, put);
        if (g_sf_said[kind] != g_level) g_sf_said[kind] = g_level, log_(SAID[kind], 0);
    }
    if ((draw = (sf_draw_fn)g_api->function_at(f)) != 0) draw(a);
    if (at && put != was) { if (kind == 4) wr16(at, (uint16_t)was); else wr32(at, was); }
    return 1;
}
/* From the hero's update: the burst found after a rise of the most Nanotech (g_nb_watch, overhealth.h's oh_recount), and
 * the mod's pair put first in this tick's list. */
static void sf_tick(void) {
    uint32_t count, fns, args, tramp = ol_tramp(), m, end, n, i;
    if (g_nb_moby && (!S.nano_flash || rd16(g_nb_moby + 0xAAu) != 0xCE7u || rd8(g_nb_moby + 0x20) >= 0x80)) g_nb_moby = 0;
    if (S.nano_flash && !g_nb_moby && g_nb_watch > 0) {
        g_nb_watch--, end = moby_end();
        for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
            if (rd16(m + 0xAAu) == 0xCE7u && rd8(m + 0x20) < 0x80) {
                g_nb_moby = m, g_nb_watch = 0;
                if (g_sf_said[1] != g_level) log_("Nanotech upgrade: its burst found (the flash held back from the game's draw list)", 0);
                break;
            }
    }
    if (!tramp || !g_version_color_original || !(g_nb_moby || S.hk22_flash || S.vaporizer_flash || S.nuke_flash)) return;
    count = R(NB_LIST[D - DISCS][0]), fns = R(NB_LIST[D - DISCS][1]), args = R(NB_LIST[D - DISCS][2]);
    if (!in_ram(count) || (n = rd32(count)) >= 64u) return;
    for (i = 0; i < n; i++) if (rd32(args + 4u * i) == SF_KEY) return; /* there already */
    for (i = n; i > 0; i--) wr32(fns + 4u * i, rd32(fns + 4u * (i - 1u))), wr32(args + 4u * i, rd32(args + 4u * (i - 1u)));
    wr32(fns, tramp), wr32(args, SF_KEY), wr32(count, n + 1u);
}
/* 1.1.1 (the user, 1 Jan: Gold Bolts still wore the Platinum Bolt's aura): the bolt's update spawns its glow into the particle
 * pool, each particle in its colour as made: four fading rings between it and the camera each tick
 * (part_draw_bolt_glow_rings) and now and then sparkles at its middle. 0.0.102's word swap around the update never showed in
 * the game, so now the particles themselves are made gold right after a Gold Bolt's update, before the picture: each live one
 * within 1.2 units of its middle whose colour isn't gold yet takes gold (gold_of: its brightness and alpha kept). The same
 * after the displays' and the Notak ghost's rings, and a pass in the hero's update for any made outside the update. Logged
 * once a level visit: how many, and the colours they had. */
static int g_gr_n, g_gr_gate, g_gr_said = -2, g_gr_ticks, g_gr_was_n;
static uint32_t g_gr_was[4];
static void gold_near(const float p[3]) {
    uint32_t pool, at = R(PART_POOL[D - DISCS]);
    int highest, i, j;
    if (!in_ram(at) || !in_ram(pool = rd32(at))) return;
    highest = (int32_t)rd32(at + 8);
    for (i = 0; i <= highest && i < 2048; i++) {
        uint32_t r = pool + 0x40u * (uint32_t)i, c, g;
        float dx, dy, dz, d;
        if (rd8(r + 1) & 0x80) continue; /* a free record */
        dx = rdf(r + 0x10) - p[0], dy = rdf(r + 0x14) - p[1], dz = rdf(r + 0x18) - p[2], d = dx * dx + dy * dy + dz * dz;
        if (!(d <= 1.44f)) continue;
        c = rd32(r + 4), g = gold_of(c);
        if (c == g) continue; /* gold already */
        for (j = 0; j < g_gr_was_n && g_gr_was[j] != c; j++) {}
        if (j == g_gr_was_n && g_gr_was_n < 4) g_gr_was[g_gr_was_n++] = c;
        wr32(r + 4, g), g_gr_n++;
    }
}
static void gold_near_moby(uint32_t m) {
    float p[3];
    p[0] = rdf(m + 0x10), p[1] = rdf(m + 0x14), p[2] = rdf(m + 0x18);
    gold_near(p);
}
/* From the hero's update: the Gold Bolts on this level, and the log. */
static void gold_glow_pass(void) {
    int i, live = 0;
    for (i = 0; i < GOLD_COUNT; i++) {
        uint32_t m;
        if (g_gb[i].level != g_level || g_gold_slot[i] < 0) continue;
        m = moby_base() + 0x100u * (uint32_t)g_gold_slot[i];
        if (rd16(m + 0xAA) != BOLT_CLASS || rd8(m + 0x20) >= 0x80) continue;
        gold_near_moby(m), live = 1;
    }
    if (!live || g_gr_said == g_level || ++g_gr_ticks < 180) return;
    {
        char b[200];
        int n = sappend(b, 0, sizeof b, "Gold Bolt glow: ");
        put_int(b, &n, g_gr_n), n = sappend(b, n, sizeof b, " particles made gold in 3 s (its update seen ");
        put_int(b, &n, g_gr_gate), n = sappend(b, n, sizeof b, " times); colours they had:");
        for (i = 0; i < g_gr_was_n; i++) n = sappend(b, n, sizeof b, " "), put_hex(b, &n, g_gr_was[i]);
        b[n] = 0, log_(b, 0);
    }
    g_gr_said = g_level, g_gr_ticks = 0, g_gr_n = 0, g_gr_gate = 0, g_gr_was_n = 0;
}
static int bronze_gate(void* user, int slot, int phase) {
    uint32_t m;
    (void)user;
    m = moby_base() + 0x100u * (uint32_t)slot;
    if (phase == OPENRAC_MOBY_AFTER && gold_bolt_slot(slot)) gold_near_moby(m), g_gr_gate++; /* 1.1.1 */
    if (phase == OPENRAC_MOBY_AFTER && g_glow_swapped) glow_set(0), g_glow_swapped = 0; /* 0.0.102 */
    else if (phase != OPENRAC_MOBY_AFTER && g_glow_w_level == g_level && gold_bolt_slot(slot)) glow_set(1), g_glow_swapped = 1;
    if (phase == OPENRAC_MOBY_AFTER) {
        if (g_puff_swapped) wr32(g_puff_c_at, g_puff_c), wr32(g_puff_s_at, g_puff_s), g_puff_swapped = 0;
        return 0;
    }
    m = moby_base() + 0x100u * (uint32_t)slot;
    if (!is_coin(m) || bronze_find(m) < 0) return 0; /* the class first: most mobys are no coin */
    if (!g_puff_c_at) {
        g_puff_c_at = R(PUFF_COLOUR[D - DISCS]), g_puff_s_at = R(PUFF_SIZE[D - DISCS]);
        if (!in_ram(g_puff_c_at) || !in_ram(g_puff_s_at)) { g_puff_c_at = 0; return 0; }
    }
    g_puff_c = rd32(g_puff_c_at), g_puff_s = rd32(g_puff_s_at);
    /* black: the puff adds no light the one picture it is drawn before bronze_glow makes it darken */
    wr32(g_puff_c_at, g_puff_c & 0xFF000000u), wrf(g_puff_s_at, rdf(g_puff_s_at) * 2.0f);
    g_puff_swapped = 1, g_puff_gated++;
    if (g_puff_said != g_level) {
        char b[120];
        int n = sappend(b, 0, sizeof b, "Bronze glow: made bronze as the coin makes it (the game's colour ");
        put_hex(b, &n, g_puff_c), n = sappend(b, n, sizeof b, ")");
        b[n] = 0, log_(b, 0), g_puff_said = g_level;
    }
    return 0;
}

static void bronze_level(void);
static void bronze_tick(void) {
    static int level = -3;
    int k;
    if (level != g_level) level = g_level, bronze_level();
    pitch_back(); /* only the collect right before it plays lower */
    for (k = 0; k < BRONZE_MAX; k++) {
        uint32_t m = g_bronze[k], v;
        if (!m) continue;
        if (!is_coin(m)) { g_bronze[k] = 0; continue; } /* gone: its slot is something else now */
        /* 0.0.39: the look again every tick (the user: they went back to a normal bolt after about 10 s on
         * the ground). OpenRAC drops a moby's material once a frame's list of live mobys leaves it out
         * (mod_play.cpp moby_materials: "listed before and not now: the game removed it"), which a coin
         * lying still can be; the slot's model is kept while the slot holds it, set again each second. */
        if (g_material && g_material(g_mod, m, KIND_MAT(g_bkind[k]), KIND_RGB(g_bkind[k])) != 0) g_material(g_mod, m, 1u, KIND_RGB(g_bkind[k]));
        if (!(g_now % 30)) bronze_look(m, 1, g_bkind[k]);
        v = rd32(m + 0x68);
        { /* Bronze 50% of the pull, Cobalt 25% */
            float cap = g_bkind[k] == 2 ? COBALT_PULL : BRONZE_PULL;
            if (in_ram(v) && rdf(v + 0x64) > cap) wrf(v + 0x64, cap);
        }
    }
}
static void bronze_level(void) { /* a new level: its coins are new */
    int k;
    for (k = 0; k < BRONZE_MAX; k++) g_bronze[k] = 0, g_bkind[k] = 0;
    g_pitch_def = 0; /* the old level's definitions are gone with it */
}
